. (Join-Path $PSScriptRoot 'cc65_compile.ps1')
# Shared discovery for build/test scripts: optional portable root, then PATH.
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
