[CmdletBinding()]
param([Parameter(Mandatory=$true)][ValidateSet('6502','z80')][string]$Machine,
      [string]$OutDir='output',[string]$ToolRoot=$(if($env:JRE8BOS_TOOLROOT){$env:JRE8BOS_TOOLROOT}else{''}))
& (Join-Path $PSScriptRoot 'build_editor.ps1') -Frontend VI -Machine $Machine -OutDir $OutDir -ToolRoot $ToolRoot