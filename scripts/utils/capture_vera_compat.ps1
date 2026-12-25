[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][Alias('Port')][ValidateNotNullOrEmpty()][string]$PortName,
    [Parameter(Mandatory=$true)][string]$OutFile,
    [ValidateRange(1200,115200)][int]$Baud=38400,
    [string]$CompareWith
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/raycast_serial.ps1')
. (Join-Path $PSScriptRoot 'vera_compat_report.ps1')
$target=[IO.Path]::GetFullPath($OutFile)
$log=$target+'.serial.txt'
foreach($path in @($target,$log)) { if(Test-Path -LiteralPath $path) { throw "Refusing to overwrite $path" } }
$parent=Split-Path $target -Parent
if(!(Test-Path -LiteralPath $parent)) { New-Item -ItemType Directory -Force $parent | Out-Null }
$reference=if($CompareWith) { Get-Content -LiteralPath $CompareWith -Raw | ConvertFrom-Json } else { $null }
$script:port=$null
$text=''
function Write-NewReportFile([string]$Path,[string]$Value) {
    $bytes=[Text.Encoding]::UTF8.GetBytes($Value)
    $file=[IO.File]::Open($Path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try { $file.Write($bytes,0,$bytes.Length) } finally { $file.Dispose() }
}
try {
    $script:port=[IO.Ports.SerialPort]::new($PortName,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $script:port.Handshake=[IO.Ports.Handshake]::None
    $script:port.DtrEnable=$true; $script:port.RtsEnable=$true
    $script:port.ReadTimeout=1000; $script:port.WriteTimeout=2000; $script:port.ReadBufferSize=65536
    $script:port.Open(); $script:port.DiscardInBuffer()
    $reports=@()
    foreach($attempt in 1..2) {
        Send-Console "VERACOMP`r"
        $capture=Read-Console -Milliseconds 120000 -Prompt
        $text+=$capture
        $report=ConvertFrom-VeraCompatReport $capture
        if(!$report.restored) { throw 'VERACOMP reported incomplete register restoration.' }
        $reports+=,$report
    }
    $repeat=@(Compare-VeraCompatReport $reports[0] $reports[1])
    if($repeat.Count) { throw 'Controlled compatibility observations changed between repeated launches.' }
    Send-Console "DIR`r"
    $directory=Read-Console -Milliseconds 30000 -Prompt
    $text+=$directory
    if($directory -notmatch ' entries' -or $directory -notmatch '(?m)A:\\>\s*$') { throw 'DIR did not complete after compatibility observation.' }
    $record=[ordered]@{port=$PortName;baud=$Baud;utc=[DateTime]::UtcNow.ToString('o');
        repeat_matches=$true;directory_passed=$true;report=$reports[1]}
    if($reference) {
        $baseline=if($reference.report){$reference.report}else{$reference}
        $record.comparison=@(Compare-VeraCompatReport $baseline $reports[1])
    }
    Write-NewReportFile $target ($record | ConvertTo-Json -Depth 12)
    Write-Output "Saved $target; repeated observations match and DIR passed."
    Write-Output "Version: $($reports[1].version); DCSEL mask: $($reports[1].dcsel_mask); CRC32: $($reports[1].crc32)"
    if($reference) { Write-Output "Controlled differences from reference: $($record.comparison.Count)" }
} finally {
    try { if($text) { Write-NewReportFile $log $text } }
    finally { if($script:port) { $script:port.Dispose() } }
}
