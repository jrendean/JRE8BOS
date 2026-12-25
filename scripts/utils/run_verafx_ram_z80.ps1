[CmdletBinding()]
param([Alias('Port')][ValidateNotNullOrEmpty()][string]$PortName='COM4',
      [string]$OutFile='output/verafx-z80-ram.json')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/raycast_serial.ps1')
. (Join-Path $PSScriptRoot 'vera_fx_report.ps1')
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot 'vera_flash_transport.cs') }
$target=[IO.Path]::GetFullPath($OutFile)
foreach($path in @($target,($target+'.serial.txt'))) { if(Test-Path -LiteralPath $path) { throw "Refusing to overwrite $path" } }
New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
$root=Join-Path $repo 'output/tools/verafx-ram'
New-Item -ItemType Directory -Force $root | Out-Null
$binary=Join-Path $root 'VERAFX.BIN'
$zcc=Resolve-ToolchainTool -Tool z88dk -Command zcc
# Existing C app/SDK/transport, relocated by the linker. No new assembly.
& $zcc +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DJRE8BOS_APP -DVERAFX_RAM_ENTRY "-I$repo/src/include" "-I$repo/src/apps/common" `
    (Join-Path $repo 'src/platform/z80/app/app_syscall.asm') (Join-Path $repo 'src/platform/z80/common/io_z80.asm') `
    (Join-Path $repo 'src/apps/diag/verafx.c') (Join-Path $repo 'src/apps/common/app_platform_vera.c') -bn $binary -m -Cl-r24576
if($LASTEXITCODE) { throw 'RAM diagnostic build failed.' }
$bytes=[IO.File]::ReadAllBytes($binary)
$map=[IO.File]::ReadAllText((Join-Path $root 'VERAFX.map'))
$entry=[Convert]::ToInt32([regex]::Match($map,'(?m)^_transient_main\s*= \$([0-9A-F]+)').Groups[1].Value,16)
$baseAddress=0x6000
if(!$bytes.Length -or $bytes.Length -gt 0x1800 -or $entry -lt $baseAddress -or $entry -ge $baseAddress+$bytes.Length -or
   $map -notmatch '(?m)^__code_compiler_head\s*= \$6000') { throw 'RAM image/map is outside the reviewed free transient arena.' }
$debug=[IO.File]::ReadAllBytes((Join-Path $repo 'output/sd/z80/UTILS/DEBUG.COM'))
if($debug.Length -gt 0x6000-0x2d00) { throw 'The staged DEBUG loader overlaps the diagnostic RAM range.' }
$crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($debug,$debug.Length)
$script:port=$null;$text=''
try {
    $script:port=[IO.Ports.SerialPort]::new($PortName,38400,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $script:port.Handshake=[IO.Ports.Handshake]::None;$script:port.DtrEnable=$true;$script:port.RtsEnable=$true
    $script:port.ReadTimeout=1000;$script:port.WriteTimeout=2000;$script:port.ReadBufferSize=65536
    $script:port.Open();$script:port.DiscardInBuffer()
    Send-Console "CRC32 UTILS/DEBUG.COM`r"
    $part=Read-Console -Milliseconds 30000 -Prompt;$text+=$part
    if($part -notmatch ('(?m)^'+$crc+'  UTILS/DEBUG\.COM\r?$')) { throw 'The known DEBUG loader is not installed.' }
    Send-Console "DEBUG LOADHEX`r"
    $part=Read-Console -Milliseconds 1000;$text+=$part
    if($part -notmatch 'Paste Intel HEX') { throw 'DEBUG did not enter Intel HEX loading.' }
    for($offset=0;$offset -lt $bytes.Length;$offset+=16) {
        $count=[Math]::Min(16,$bytes.Length-$offset);$address=$baseAddress+$offset
        $sum=$count+($address -band 255)+($address -shr 8)
        $line=':{0:X2}{1:X4}00' -f $count,$address
        for($i=0;$i -lt $count;++$i) { $value=[int]$bytes[$offset+$i];$sum+=$value;$line+=('{0:X2}' -f $value) }
        $line+=('{0:X2}' -f ((-$sum) -band 255))
        Send-Console ($line+"`r")
        $part=Read-Console -Milliseconds 100;$text+=$part
        if($part -match 'ERR:|Load failed') { throw 'DEBUG rejected an Intel HEX record.' }
        if(!($offset%512)) { Write-Output "Transferred $offset / $($bytes.Length) RAM bytes" }
    }
    Send-Console ":00000001FF`r"
    $part=Read-Console -Milliseconds 10000 -Prompt;$text+=$part
    if($part -notmatch ('Loaded \$'+('{0:X4}' -f $bytes.Length)+' bytes')) { throw 'DEBUG load byte count differs.' }
    $reports=@()
    foreach($attempt in 1..2) {
        Send-Console ('DEBUG RUN ${0:X4}' -f $entry);Send-Console "`r"
        $part=Read-Console -Milliseconds 30000 -Prompt;$text+=$part
        $reports+=,(ConvertFrom-VeraFxReport $part)
    }
    Send-Console "DIR`r"
    $part=Read-Console -Milliseconds 30000 -Prompt;$text+=$part
    if($part -notmatch ' entries') { throw 'DIR failed after the RAM diagnostic.' }
    [ordered]@{machine='z80';port=$PortName;utc=[DateTime]::UtcNow.ToString('o');transport='existing DEBUG LOADHEX/RUN';debug_crc32=$crc;
        ram_base=$baseAddress;entry=$entry;bytes=$bytes.Length;ram_file_sha256=(Get-FileHash $binary).Hash;
        intel_hex_checksums='validated by DEBUG';reports=$reports;directory_passed=$true} |
        ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $target -Encoding UTF8
    $reports | ConvertTo-Json -Depth 4
} finally {
    try { if($text) { [IO.File]::WriteAllText(($target+'.serial.txt'),$text) } }
    finally { if($script:port) { $script:port.Dispose() } }
}
