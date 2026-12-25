$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
# Load only the two console helpers from the real companion, without opening
# a port or running its parameterized upload body.
$tokens=$null;$errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile((Join-Path $repo 'scripts/utils/sd_upload.ps1'),[ref]$tokens,[ref]$errors)
if($errors.Count){throw 'Upload script does not parse'}
foreach($name in @('Wait-SdUploadPrompt','Confirm-SdUploadStoredFile')) {
    $fn=$ast.Find({param($node) $node -is [Management.Automation.Language.FunctionDefinitionAst] -and $node.Name -eq $name},$true)
    if(!$fn){throw "Missing real upload helper $name"}
    Set-Item -Path "Function:$name" -Value $fn.Body.GetScriptBlock()
}
class SdConsoleFixture {
    [string]$Pending
    [string]$Reply
    [string]$Written=''
    [string]$Command
    [bool]$PrematureWrite=$false
    SdConsoleFixture([string]$prompt,[string]$command,[string]$reply){$this.Pending=$prompt;$this.Command=$command;$this.Reply=$reply}
    [string] ReadExisting(){if(!$this.Pending){return ''};$text=$this.Pending;$this.Pending='';return $text}
    [void] Write([string]$text){if($this.Pending){$this.PrematureWrite=$true};$this.Written+=$text;if($this.Written.EndsWith("`r")){$this.Pending=$this.Reply}}
}
foreach($prompt in @("SDRECV: saved`r`nA:\>","SDRECV: saved`r`nA:\OS>")) {
    $fixture=[SdConsoleFixture]::new($prompt,"CRC32 A:/FILE.BIN`r","CRC32 A:/FILE.BIN`r`n1234ABCD  A:/FILE.BIN`r`nA:\>")
    Confirm-SdUploadStoredFile $fixture A:/FILE.BIN ([uint32]0x1234ABCD)
    if($fixture.PrematureWrite -or $fixture.Written -ne $fixture.Command){throw 'Readback started before the app returned or sent the wrong command'}
}
foreach($reply in @("DEADBEEF  A:/FILE.BIN`r`nA:\>","1234ABCD  A:/OTHER.BIN`r`nA:\>","Unknown: CRC32`r`nA:\>")) {
    $fixture=[SdConsoleFixture]::new("A:\>","CRC32 A:/FILE.BIN`r",$reply);$message=''
    try{Confirm-SdUploadStoredFile $fixture A:/FILE.BIN ([uint32]0x1234ABCD)}catch{$message=$_.Exception.Message}
    if($message -notmatch 'upload committed.*readback verification failed.*before retrying'){throw 'Stored mismatch/missing utility lost the committed-outcome warning'}
    if($fixture.Written -ne $fixture.Command){throw 'Readback failure retried or changed the upload'}
}
$fixture=[SdConsoleFixture]::new("A:\OS>","CRC32 FILE.BIN`r","ABCDEF01  FILE.BIN`r`nA:\OS>")
Confirm-SdUploadStoredFile $fixture FILE.BIN ([Convert]::ToUInt32('ABCDEF01',16))
if($fixture.Written -ne $fixture.Command){throw 'Relative-path/high-bit CRC readback failed'}
$fixture=[SdConsoleFixture]::new('', '', '')
$failed=$false
try{Wait-SdUploadPrompt $fixture -TimeoutMilliseconds 25 | Out-Null}catch{$failed=$_.Exception.Message -match 'Timed out'}
if(!$failed -or $fixture.Written){throw 'Missing prompt did not time out without sending a command'}
Write-Output 'PASS: real PC readback helpers, root/nonroot prompts, stored mismatch, wrong file, missing CRC32 and bounded prompt wait'
