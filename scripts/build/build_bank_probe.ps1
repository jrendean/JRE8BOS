param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference='Stop';$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=Join-Path $repo 'output/tests/basic';New-Item -ItemType Directory -Force -Path $root | Out-Null
Push-Location $repo
try {
    foreach($board in $Machine) {
        $probe=Join-Path $root "$board-bank.COM"
        if($board -eq '6502') {
            $compiler=Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
            $options=@('--cpu','65C02','-t','none','-Os','-D_6502','-DJRE8BOS_APP','-Isrc/include','-Isrc/apps/common',
                'src/platform/6502/app/transient_start.s','src/platform/6502/app/app_syscall.s','tests/basic/bank_api.c',
                '-C','src/platform/6502/app/transient.cfg','-o',$probe)
            if((Invoke-Cc65Build -Compiler $compiler -CompilerArguments $options -BaseDirectory $repo)){throw '6502 bank probe build failed'}
        } else {
            $layout=Join-Path $root 'bank-probe-memory.asm'
            $text=(Get-Content src/platform/z80/app/transient_memory.asm -Raw) -replace '(?im)^org 0x7800\r?\n',''
            [IO.File]::WriteAllText($layout,$text)
            & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) +z80 --no-crt -SO3 --opt-code-size --dataseg code_crt_common --constseg rodata_compiler -D_Z80 -DJRE8BOS_APP -Isrc/include -Isrc/apps/common $layout src/platform/z80/app/transient_start.asm src/platform/z80/app/app_syscall.asm tests/basic/bank_api.c -bn $probe
            if($LASTEXITCODE){throw 'Z80 bank probe build failed'}
        }
    }
} finally {Pop-Location}
