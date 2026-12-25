param([switch]$Guest,[ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'))
$ErrorActionPreference='Stop'
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name file-picker -Sources @('tests/control/file_picker_test.c','src/apps/common/app_picker_model.c','src/sys/sys_path.c','src/sys/sys_string.c') -SymbolPrefix picker_test -Z80Define PICKER_Z80_TEST
# Independent arithmetic oracle for every immutable gain byte, including the
# signed half and floor rounding. No table macros or mixer code are reused.
foreach($cpu in $Machine) {
    $bytes=[IO.File]::ReadAllBytes("output/$cpu/PCMGAIN.OVL")
    $stride=if($cpu -eq 'z80'){256}else{128}
    if($bytes.Length -ne 20+256+11*$stride -or $bytes[20] -ne 0 -or $bytes[21] -ne 17){throw "Invalid gain module: $cpu"}
    $row=0
    foreach($gain in @(3,5,6,7,9,10,11,12,13,14,15)) {
        for($sample=0;$sample -lt $stride;$sample++) {
            $signed=if($sample -ge 128){$sample-256}else{$sample}
            $expected=([int][Math]::Floor($signed*$gain/32.0)) -band 255
            if($bytes[20+256+$row*$stride+$sample] -ne $expected){throw "Gain byte mismatch: $cpu/$gain/$sample"}
        }
        ++$row
    }
    Write-Output "PASS: $cpu all gain table bytes"
}
if($Guest) {
    & (Join-Path $PSScriptRoot 'test_editor_guest.ps1') -OnlyCase picker,picker-mod,picker-missing -Machine $Machine
}
