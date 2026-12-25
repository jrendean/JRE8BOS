[CmdletBinding()]
param([Parameter(Mandatory=$true)][Alias('Port')][ValidateNotNullOrEmpty()][string]$PortName,
      [Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [Parameter(Mandatory=$true)][string]$OutFile)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/raycast_serial.ps1')
. (Join-Path $PSScriptRoot 'vera_fx_report.ps1')
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) { Add-Type -Path (Join-Path $PSScriptRoot 'vera_flash_transport.cs') }
$target=[IO.Path]::GetFullPath($OutFile);$log=$target+'.serial.txt'
foreach($path in @($target,$log)) { if(Test-Path -LiteralPath $path) { throw "Refusing to overwrite $path" } }
$parent=Split-Path $target -Parent
if(!(Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Force $parent | Out-Null }
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$bytes=[IO.File]::ReadAllBytes((Join-Path $repo "output/sd/$Machine/DIAG/VERAFX.COM"))
$crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes,$bytes.Length)
$script:port=$null;$text=''
try {
    $script:port=[IO.Ports.SerialPort]::new($PortName,38400,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $script:port.Handshake=[IO.Ports.Handshake]::None;$script:port.DtrEnable=$true;$script:port.RtsEnable=$true
    $script:port.ReadTimeout=1000;$script:port.WriteTimeout=2000;$script:port.ReadBufferSize=65536
    $script:port.Open();$script:port.DiscardInBuffer()
    Send-Console "CRC32 DIAG/VERAFX.COM`r"
    $capture=Read-Console -Milliseconds 30000 -Prompt;$text+=$capture
    if($capture -notmatch ('(?m)^'+$crc+'  DIAG/VERAFX\.COM\r?$')) { throw "On-card VERAFX.COM must have CRC32 $crc; update the CPU-specific staged file." }
    $reports=@()
    foreach($attempt in 1..2) {
        Send-Console "VERAFX`r"
        $capture=Read-Console -Milliseconds 120000 -Prompt;$text+=$capture
        $reports+=,(ConvertFrom-VeraFxReport $capture)
    }
    Send-Console "DIR`r"
    $directory=Read-Console -Milliseconds 30000 -Prompt;$text+=$directory
    if($directory -notmatch ' entries' -or $directory -notmatch '(?m)A:\\>\s*$') { throw 'DIR did not complete after VERAFX.' }
    $record=[ordered]@{machine=$Machine;port=$PortName;utc=[DateTime]::UtcNow.ToString('o');file_crc32=$crc;
        expected_profile=$(if($Machine -eq 'z80'){'r48.156.1-z80'}else{'r48.156.1'});
        reports=$reports;repeat_matches=($reports[0].data -ceq $reports[1].data -and $reports[0].read_steps -ceq $reports[1].read_steps);directory_passed=$true}
    $record | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $target -Encoding UTF8
    $matched=if($Machine -eq 'z80'){$reports[0].z80_matches -and $reports[1].z80_matches}else{$reports[0].matches -and $reports[1].matches}
    if(!$record.repeat_matches -or !$matched) { throw "FX compatibility differs; results retained at $target" }
    Write-Output "PASS: $Machine on-card CRC32 $crc; both 29-byte FX observations match, scratch restored and DIR passed. Saved $target"
} finally {
    try { if($text) { [IO.File]::WriteAllText($log,$text) } }
    finally { if($script:port) { $script:port.Dispose() } }
}
