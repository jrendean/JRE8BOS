param([string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=Join-Path $repo 'output/tests/z80-startup'
New-Item -ItemType Directory -Force $out | Out-Null
$compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$simulator=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$fixture=Join-Path $out 'fixture.asm'
[IO.File]::WriteAllText($fixture,@'
SECTION code_compiler
PUBLIC _startup_call, _startup_stop, _transient_main
EXTERN _transient_start
_startup_call:
    ld sp,$83FF
    call _transient_start
_startup_stop:
    jr _startup_stop
_transient_main:
    ret
'@)
foreach($length in @(0,1,2,255,256,257)) {
    $layout=Join-Path $out 'layout.asm'
    [IO.File]::WriteAllText($layout,"org `$2D00`nSECTION code_crt_init`nSECTION code_compiler`nSECTION BSS`norg `$7800`ndefs $length`nSECTION BSS_UNINITIALIZED`n")
    $binary=Join-Path $out 'startup.bin'
    & $compiler +z80 --no-crt $layout src/platform/z80/app/transient_start.asm $fixture -bn $binary -m
    if($LASTEXITCODE){throw 'Z80 startup fixture build failed'}
    $map=Get-Content (Join-Path $out 'startup.map') -Raw
    function Address([string]$symbol) {
        $m=[regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*= \$([0-9A-F]+)')
        if(!$m.Success){throw "Missing startup symbol: $symbol"}
        [Convert]::ToInt32($m.Groups[1].Value,16)
    }
    if((Address '__BSS_head') -ne 0x7800 -or (Address '__BSS_UNINITIALIZED_head') -ne 0x7800+$length){throw 'Invalid fixture BSS layout'}
    $memory=New-Object byte[] 65536
    for($i=0x77FF;$i -le 0x7800+$length;++$i){$memory[$i]=0xA5}
    $program=[IO.File]::ReadAllBytes($binary)
    [Array]::Copy($program,0,$memory,0x2D00,$program.Length)
    $inputFile=Join-Path $out 'input.bin'; $outputFile=Join-Path $out 'output.bin'
    [IO.File]::WriteAllBytes($inputFile,$memory)
    & $simulator -pc ((Address '_startup_call').ToString('X')) -end ((Address '_startup_stop').ToString('X')) -counter 100000 -output $outputFile $inputFile | Out-Null
    if($LASTEXITCODE){throw 'Z80 startup simulation failed'}
    $result=[IO.File]::ReadAllBytes($outputFile)
    if($result[0x77FF] -ne 0xA5 -or $result[0x7800+$length] -ne 0xA5){throw "Startup writes outside $length BSS bytes"}
    for($i=0;$i -lt $length;++$i){if($result[0x7800+$i]){throw "Startup did not clear BSS byte $i"}}
    Write-Output "PASS: Z80 transient startup clears exactly $length bytes"
}
