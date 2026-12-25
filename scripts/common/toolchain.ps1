. (Join-Path $PSScriptRoot 'cc65_compile.ps1')
# Shared discovery for build/test scripts: optional portable root, then PATH.
function Enter-HostCompilerEnvironment {
    if(Get-Command cl -CommandType Application -ErrorAction SilentlyContinue){return}
    $finder=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if(!(Test-Path $finder)){throw 'Host guest tests require Visual Studio C++ tools; see GETTING_STARTED.md'}
    $installation=& $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$installation){throw 'Visual Studio C++ tools not found'}
    Import-Module (Join-Path $installation 'Common7/Tools/Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $installation -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
}

function Resolve-ToolchainTool {
    param(
        [string]$ToolRoot,
        [Parameter(Mandatory=$true)][string]$Tool,
        [Parameter(Mandatory=$true)][string]$Command
    )
    $windowsHost = $env:OS -eq 'Windows_NT'
    if (-not $ToolRoot) {
        $ToolRoot = if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT }
                    elseif ($windowsHost) { 'C:/JRE8BOS-Tools' }
                    else { Join-Path $HOME '.local/jre8bos-tools' }
    }
    $suffix = if ($windowsHost) { '.exe' } else { '' }
    $candidate = Join-Path $ToolRoot "$Tool/bin/$Command$suffix"
    if (Test-Path -LiteralPath $candidate -PathType Leaf) { return $candidate }
    $found = Get-Command $Command -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($found) { return $found.Source }
    throw "Missing $Command. Install $Tool under $ToolRoot or add its bin directory to PATH. See GETTING_STARTED.md."
}

# Guest suites share one strict host build contract. Keep each executable's
# objects separate so parallel suites cannot race on a common guest.obj.
# Compilation output is informational; the only pipeline result is the path.
function Build-HostGuestHarness {
    param([Parameter(Mandatory=$true)][string]$Destination,
          [string]$Source='tests/basic/guest.c')
    Enter-HostCompilerEnvironment
    $repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
    $library=Join-Path $repo 'output/emulator/msvc/jre8emu_core.lib'
    if(!(Test-Path -LiteralPath $library)){throw 'Build the existing emulator core first: make emulator'}
    $binary=if([IO.Path]::IsPathRooted($Destination)){$Destination}else{Join-Path $repo $Destination}
    $sourcePath=if([IO.Path]::IsPathRooted($Source)){$Source}else{Join-Path $repo $Source}
    $objects=Join-Path (Split-Path $binary -Parent) ([IO.Path]::GetFileNameWithoutExtension($binary)+'-build')
    New-Item -ItemType Directory -Force $objects | Out-Null
    & cl /nologo /MD /O2 /W4 /WX /D_CRT_SECURE_NO_WARNINGS "/I$repo/emulator/include" $sourcePath $library "/Fo$objects/" "/Fe$binary" | ForEach-Object {Write-Host $_}
    if($LASTEXITCODE){throw "Guest harness compilation failed: $Source"}
    return $binary
}
