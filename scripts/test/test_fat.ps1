param(
    [string]$ToolRoot = $(if ($env:JRE8BOS_TOOLROOT) { $env:JRE8BOS_TOOLROOT } else { '' }),
    [ValidateRange(0,71)][int[]]$Cases=@(),
    [switch]$Services,
    [ValidateSet('default','resident','rom')][string]$MountProfile='default'
)
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$ErrorActionPreference = 'Stop'
if (!$Cases.Count) { $Cases = if ($MountProfile -ne 'default') { @(71) } elseif ($Services) { @(51..70) } else { @(0..50) } }
if($MountProfile -ne 'default' -and ($Services -or @($Cases | Where-Object {$_ -ne 71}).Count)) {throw 'Mount profiles use read-only scenario 71; app-copy/label profiles require independent storage'}
if($MountProfile -eq 'default' -and 71 -in $Cases) {throw 'Scenario 71 requires a resident or ROM mount profile'}
$serviceDefine = @(if ($Services) { '-DFAT_SERVICE_TEST' })
$mountDefine = @(if ($MountProfile -eq 'resident') { '-DJRE8BOS_SYSTEM' } elseif ($MountProfile -eq 'rom') { '-DJRE8BOS_ROM' })
$repoRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$testOutput = Join-Path $repoRoot 'output/tests/fat'
New-Item -ItemType Directory -Force -Path $testOutput | Out-Null
$compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65
$simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command sim65
$sources = @('tests/fat/memory_test.c', 'src/drivers/fat_read.c',
    'src/drivers/fat_legacy_lookup.c',
    'src/drivers/fat_write_common.c', 'src/drivers/fat_copy.c', 'src/drivers/fat_file_entry.c','src/drivers/fat_file_write.c', 'src/drivers/fat_file_append.c',
    'src/drivers/fat_delete.c', 'src/drivers/fat_rename.c', 'src/drivers/fat_rmdir.c',
    'src/drivers/fat_entry_reload.c', 'src/apps/common/app_fat_copy.c', 'src/apps/common/app_fat_del.c', 'src/apps/common/app_fat_prepare.c')
if ($Services) { $sources += 'src/apps/common/app_fat_file_range.c' }
if ($MountProfile -eq 'resident') { $sources += 'src/sys/sys_string.c' }
$objects = @()
foreach ($source in $sources) {
    $object = Join-Path $testOutput ([IO.Path]::GetFileNameWithoutExtension($source) + '.o')
    & $compiler -t sim65c02 -Os @serviceDefine @mountDefine -DFAT_FILE_STREAM -DFAT_READ_CURSOR -Isrc/include -Isrc/apps/common -Isrc/drivers -c -o $object $source
    if ($LASTEXITCODE -ne 0) { throw "FAT test compilation failed: $source" }
    $objects += $object
}
$binary = Join-Path $testOutput 'fat_test'
& $compiler -t sim65c02 -m (Join-Path $testOutput 'fat_test.map') -o $binary @objects
if ($LASTEXITCODE -ne 0) { throw 'FAT test link failed' }
$scenarios = @('multi-cluster', 'empty', 'partial', 'nested', 'partition',
    'overwrite', 'disk-full', 'source-read-failure', 'data-write-failure',
    'remount-failure', 'directory-full', 'legacy-lookup', 'write-new', 'write-replace',
    'write-empty-new', 'write-empty-replace', 'write-data-failure', 'write-full',
    'write-readonly', 'write-directory-failure', 'write-nested', 'write-read-failure',
    'stream-new','stream-replace','stream-source-failure','stream-empty','read-cursor',
    'delete-slot','rename-slot','rmdir-slot', 'append-retained-tail', 'append-partial-tail',
    'append-publish-retry', 'append-new-cluster', 'append-truncated', 'append-empty-chain', 'volume-bound', 'bpb-overflow', 'cluster-power',
    'partition-fallback', 'cluster-range', 'lookup-cycle', 'iterator-cycle', 'insert-cycle', 'rmdir-cycle',
    'bad-cluster', 'truncated-read', 'wide-volume-bound', 'free-cluster-link', 'append-missing-chain', 'reject-fat12-partition')
$scenarios += @('cancel-before-read','cancel-after-sector','cancel-after-three','cancel-before-publish',
    'copy-replace','replace-cancel','replace-data-failure','replace-publish-failure','replace-self-alias','replace-readonly',
    'range-cross-sector','range-extend','range-at-eof','range-hole','range-overflow','range-cancel','range-read-failure',
    'range-write-failure','range-empty','range-readonly')
$scenarios += 'mount-workspace'
foreach ($mode in $Cases) {
    Write-Host "6502 FAT scenario: $($scenarios[$mode])"
    & $simulator $binary "$mode"
    if ($LASTEXITCODE -ne 0) { throw "6502 FAT scenario failed: $($scenarios[$mode])" }
}

$z80Compiler = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc
$z80Simulator = Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command z88dk-ticks
$z80Binary = (Join-Path $testOutput 'fat_z80.bin').Replace('\', '/')
& $z80Compiler +z80 --no-crt -SO3 --opt-code-size -D_Z80 -DFAT_Z80_TEST `
    @serviceDefine @mountDefine -DFAT_FILE_STREAM -DFAT_READ_CURSOR -Isrc/include -Isrc/apps/common -Isrc/drivers `
    src/platform/z80/sys/system_image_memory.asm src/platform/z80/sys/system_image_start.asm `
    @sources -o $z80Binary -m
if ($LASTEXITCODE -ne 0) { throw 'Z80 FAT test compilation failed' }
$map = Get-Content (Join-Path $testOutput 'fat_z80.map') -Raw
function Get-TestAddress([string]$symbol) {
    $match = [regex]::Match($map, '(?m)^' + [regex]::Escape($symbol) + '\s*= \$([0-9A-F]+)')
    if (!$match.Success) { throw "Missing FAT test symbol: $symbol" }
    return [Convert]::ToInt32($match.Groups[1].Value, 16)
}
$stop = (Get-TestAddress '_fat_test_stop').ToString('X')
$failure = Get-TestAddress '_fat_test_failure'
$finished = Get-TestAddress '_fat_test_finished'
if ((Get-TestAddress '__BSS_UNINITIALIZED_head') -gt 0x7F00) { throw 'FAT test BSS overlaps stack reserve' }
$program = [IO.File]::ReadAllBytes($z80Binary)
if ($program.Length -gt (0xF000 - 0x8400)) { throw 'FAT test code overlaps scenario byte' }
foreach ($mode in $Cases) {
    $memory = New-Object byte[] 65536
    [Array]::Copy($program, 0, $memory, 0x8400, $program.Length)
    $memory[0xF000] = [byte]$mode
    $inputMemory = Join-Path $testOutput 'fat_z80_input.bin'
    $outputMemory = Join-Path $testOutput 'fat_z80_output.bin'
    [IO.File]::WriteAllBytes($inputMemory, $memory)
    $cycleLimit=if($mode -eq 26){500000000}else{100000000}
    & $z80Simulator -pc 8400 -end $stop -counter $cycleLimit -output $outputMemory $inputMemory | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Z80 FAT simulation failed: $($scenarios[$mode])" }
    $result = [IO.File]::ReadAllBytes($outputMemory)
    $line = [BitConverter]::ToUInt16($result, $failure)
    if ($line -ne 0 -or $result[$finished] -ne 1) {
        throw "Z80 FAT scenario $($scenarios[$mode]) failed at line $line (or timed out)"
    }
    Write-Host "Z80 FAT scenario passed: $($scenarios[$mode])"
}

if ($Services -or $MountProfile -ne 'default') { return }
if (!$PSBoundParameters.ContainsKey('Cases')) { & $PSCommandPath -ToolRoot $ToolRoot -Services }
if (!$PSBoundParameters.ContainsKey('Cases') -and $MountProfile -eq 'default') {
    # Both mount consumers reuse their BPB sector only after decoding. Cover
    # directory/file reads, partition fallback, remount/error and volume bounds.
    foreach ($profile in @('resident','rom')) {
        & $PSCommandPath -ToolRoot $ToolRoot -MountProfile $profile
    }
}
& (Join-Path $PSScriptRoot 'test_portable_fixture.ps1') -Name audit-fat-label -Sources @('tests/fat/label_test.c','src/drivers/fat_read.c','src/drivers/fat_legacy_lookup.c','src/drivers/fat_write_common.c','src/drivers/fat_media.c','src/drivers/fat_label.c') -SymbolPrefix label_test -Z80Define FAT_LABEL_Z80_TEST -ToolRoot $ToolRoot
