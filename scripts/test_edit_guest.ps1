param([string[]]$OnlyCase=@(),[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
& (Join-Path $PSScriptRoot 'test_editor_guest.ps1') -Editor EDIT -OnlyCase $OnlyCase -Machine $Machine