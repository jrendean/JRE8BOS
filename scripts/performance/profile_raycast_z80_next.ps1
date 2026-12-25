param([ValidatePattern('^[a-z0-9-]+$')][string]$Case='selected',[switch]$Frozen,[string[]]$MakeOptions=@(),[switch]$Scenarios,[switch]$NoCost,
      [string]$Root='output/tests/raycast-z80-next',[ValidatePattern('^[a-z0-9-]+$')][string]$LogPrefix='raycast-z80-next')
# Compatibility entrypoint; maintain the shared candidate runner in one place.
& (Join-Path $PSScriptRoot 'profile_raycast_candidate.ps1') -Machine z80 -Case $Case -Frozen:$Frozen -MakeOptions $MakeOptions -Scenarios:$Scenarios -NoCost:$NoCost -Root $Root -LogPrefix $LogPrefix
