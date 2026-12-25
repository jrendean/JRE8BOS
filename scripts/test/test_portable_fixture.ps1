param([Parameter(Mandatory=$true)][string]$Name,[Parameter(Mandatory=$true)][string[]]$Sources,
      [Parameter(Mandatory=$true)][string]$SymbolPrefix,[Parameter(Mandatory=$true)][string]$Z80Define,
      [string[]]$Definitions=@(),[string[]]$Sources6502=@(),[string[]]$SourcesZ80=@(),[string[]]$Z80AssemblerDefinitions=@(),[string[]]$AssemblerDefinitions6502=@(),
      [ValidateSet(0,1,2,3)][int]$Z80Optimization=3,
      [ValidateRange(512,49152)][int]$Z80LoadAddress=0x2D00,
      [string[]]$Cc65Options=@('-Os'),
      [ValidateSet('size','speed')][string]$Z80CodeGoal='size',
      [ValidateRange(1,2000000000)][long]$MaxCycles=500000000,
      [ValidateRange(0,2000000000)][long]$MaxCycles6502=0,
      [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repoRoot "output/tests/$Name"
New-Item -ItemType Directory -Force -Path $root | Out-Null
Push-Location $repoRoot
try {
    $SourcesZ80=@($SourcesZ80 | Select-Object -Unique)
    $compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
    $extraDefines=@($Definitions | ForEach-Object {"-D$_"})
    $assemblerDefines=@($Z80AssemblerDefinitions | ForEach-Object {"-Ca-D$_"})
    $assembler65=@($AssemblerDefinitions6502 | ForEach-Object {'--asm-define';$_})
    $args65=@('-t','sim65c02','-Isrc/apps/common','-Isrc/include')+$Cc65Options+$extraDefines+$assembler65+$Sources+$Sources6502+@('-o',"$root/model-test")
    if((Invoke-Cc65Build -Compiler $compiler -CompilerArguments $args65 -BaseDirectory $repoRoot)){throw "$Name 6502 fixture build failed"}
    $cycleArgs=@(if($MaxCycles6502){'-x';"$MaxCycles6502"})
    & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65) @cycleArgs "$root/model-test"
    if($LASTEXITCODE){throw "$Name 6502 fixture failed"}
    $startup=Join-Path $root 'start.asm';$layout=Join-Path $root 'memory.asm';$binary=Join-Path $root 'model-z80.bin'
    [IO.File]::WriteAllText($startup,(Get-Content src/platform/z80/sys/system_image_start.asm -Raw).Replace('0x83FF','0xEFFF'))
    $text=(Get-Content src/platform/z80/app/transient_memory.asm -Raw) -replace '(?im)^org 0x7800\r?\n',''
    $text=$text.Replace('org 0x2D00',('org 0x'+$Z80LoadAddress.ToString('X')))
    [IO.File]::WriteAllText($layout,$text)
    $compilePreference=$ErrorActionPreference
    try {
        $ErrorActionPreference='Continue'
        & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) +z80 --no-crt "-SO$Z80Optimization" "--opt-code-$Z80CodeGoal" "-D$Z80Define" -D_Z80 -Isrc/apps/common -Isrc/include @extraDefines @assemblerDefines $layout $startup @Sources @SourcesZ80 -bn $binary -m 2>&1 | ForEach-Object { Write-Output "$_" }
        $compileExit=$LASTEXITCODE
    } finally {$ErrorActionPreference=$compilePreference}
    if($compileExit){throw "$Name Z80 fixture build failed"}
    $map=Get-Content (Join-Path $root 'model-z80.map') -Raw
    function Symbol([string]$name){$m=[regex]::Match($map,'(?m)^'+[regex]::Escape($name)+'\s*= \$([0-9A-F]+)');if(!$m.Success){throw "Missing $name"};return [Convert]::ToInt32($m.Groups[1].Value,16)}
    if((Symbol '__BSS_UNINITIALIZED_head') -gt 0xE000){throw 'Fixture overlaps test stack'}
    $memory=New-Object byte[] 65536;$program=[IO.File]::ReadAllBytes($binary)
    [Array]::Copy($program,0,$memory,$Z80LoadAddress,$program.Length)
    $inputFile=Join-Path $root 'input.bin';$outputFile=Join-Path $root 'output.bin';[IO.File]::WriteAllBytes($inputFile,$memory)
    & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks) -pc ($Z80LoadAddress.ToString('X')) -end ((Symbol "_${SymbolPrefix}_stop").ToString('X')) -counter $MaxCycles -output $outputFile $inputFile | Out-Null
    if($LASTEXITCODE){throw "$Name Z80 simulation failed"}
    $result=[IO.File]::ReadAllBytes($outputFile);$line=[BitConverter]::ToUInt16($result,(Symbol "_${SymbolPrefix}_failure"))
    if($line -or !$result[(Symbol "_${SymbolPrefix}_finished")]){throw "$Name Z80 assertion at $line or timeout"}
    Write-Output "PASS: Z80 $Name fixture"
} finally { Pop-Location }
