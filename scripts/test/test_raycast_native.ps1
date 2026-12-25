param([string]$ToolRoot='',[switch]$Reference,[ValidateSet('irq','transfer','address','dda','arithmetic','wall','sweep','columns','half-columns','rows','half-rows')][string]$Kernel='transfer',[switch]$RegisterBatch,[switch]$Outi,[ValidateSet(1,2,4,8)][int]$HalfGroup6502=1)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$suffix=if($Reference){'-c'}else{''}
$tag=if($RegisterBatch){'-regs8'}else{''}
if($Outi){$tag+='-outi'}
if($HalfGroup6502 -ne 1){$tag+="-h$HalfGroup6502"}
if($RegisterBatch -and $Kernel -notin @('columns','half-columns','rows','half-rows')){throw 'RegisterBatch requires a column probe'}
if($Outi -and ($Reference -or $Kernel -notin @('columns','half-columns','rows','half-rows'))){throw 'Outi requires a native paired transport probe'}
[string[]]$streamOptions=if($Outi){@('-Ca-DRC_COLUMN_OUTI')}else{@()}
$asm65Options=@('--asm-define',"RC_COLUMN_HALF_GROUP=$HalfGroup6502")
$root=Join-Path $repo "output/tests/raycast-native-$Kernel$suffix$tag"
New-Item -ItemType Directory -Force $root | Out-Null
Push-Location $repo
try {
    $common=@('tests/games/raycast/transfer_probe.c','src/apps/common/app_platform_vera.c','src/apps/common/app_vera_transfer.c')
    if($Reference){$common+=@('src/apps/common/app_platform_vera_span.c','src/apps/common/app_platform_vera_fill.c')}
    $kernel65=if($Reference){'src/apps/common/app_platform_vera_write_span.c'}else{'src/platform/6502/common/vera_write_span_6502.s'}
    $kernel80=if($Reference){'src/apps/common/app_platform_vera_write_span.c'}else{'src/platform/z80/common/vera_write_span_z80.asm'}
    $defines=@();$mode='transfer'
    if($Kernel -eq 'sweep') {$common[0]='tests/games/raycast/transfer_sweep_probe.c';$mode='sweep'}
    if($Kernel -eq 'address') {
        # Keep the same native buffer kernels; isolate the address transport.
        $common=@('tests/games/raycast/transfer_probe.c','src/apps/common/app_platform_vera.c','src/apps/common/app_vera_transfer.c')
        $kernel65=@('src/platform/6502/common/vera_write_span_6502.s');$kernel80=@('src/platform/z80/common/vera_write_span_z80.asm')
        if($Reference){$common+='src/apps/common/app_platform_vera_address.c'}
        else {$kernel65+='src/platform/6502/common/vera_address_6502.s';$kernel80+='src/platform/z80/common/vera_address_z80.asm'}
        $defines=@('-DAPP_VERA_NATIVE_ADDRESS')
    } elseif($Kernel -in @('columns','half-columns','rows','half-rows')) {
        $mode=$Kernel
        $common=@('tests/games/raycast/columns_probe.c','src/apps/games/raycast/columns.c','src/apps/games/raycast/render_mode.c','src/apps/common/app_platform_vera.c','src/apps/common/app_vera_transfer.c')
        $kernel65=@('src/platform/6502/common/vera_address_6502.s')
        $kernel80=@('src/platform/z80/common/vera_address_z80.asm')
        if($Reference) {$common+='src/apps/games/raycast/columns_reference.c'}
        else {$kernel65+='src/platform/6502/app/raycast_columns_6502.s';$kernel80+='src/platform/z80/app/raycast_columns_z80.asm'}
        $defines=@('-DRC_PAIRED_COLUMNS','-DAPP_VERA_NATIVE_ADDRESS')
        if($Kernel -in @('half-columns','half-rows')) {$defines+='-DRC_COLUMNS_HALF_PROBE'}
        if($Kernel -in @('rows','half-rows')) {
            $defines+=@('-DRC_COLUMN_ROWS','-DRC_COLUMNS_ROWS_PROBE')

            if($Reference){$common+='src/apps/games/raycast/column_rows.c'}
            else {$kernel65+='src/apps/games/raycast/column_rows.c';$streamOptions+='-Ca-DRC_COLUMN_ROWS_NATIVE'}
        }
        if($RegisterBatch) {
            $defines+='-DRC_COLUMN_REGS8'
            if($Reference){$common+='src/apps/common/app_platform_vera_regs8.c'}
            else {$kernel80+='src/platform/z80/common/vera_regs8_z80.asm';$kernel65+='src/platform/6502/common/vera_registers_6502.s';$asm65Options+=@('--asm-define','APP_VERA_REGS8_NATIVE')}
        }
    } elseif($Kernel -eq 'irq') {
        $mode='irq'
        $common=@('tests/games/raycast/irq_probe.c','src/apps/common/app_platform_vera.c')
        $kernel65=if($Reference){'src/apps/common/app_platform_vera_irq.c'}else{'src/platform/6502/common/vera_registers_6502.s'}
        if(!$Reference){$asm65Options+=@('--asm-define','APP_VERA_IRQ_NATIVE')}
        $kernel80=if($Reference){'src/apps/common/app_platform_vera_irq.c'}else{'src/platform/z80/common/vera_irq_z80.asm'}
    } elseif($Kernel -in @('dda','arithmetic','wall')) {
        $mode='kernel';$probe=if($Kernel -eq 'dda'){'math_probe'}else{"${Kernel}_probe"}
        $common=@("tests/games/raycast/$probe.c")
        if($Kernel -eq 'wall') {$common+='src/apps/games/raycast/render_mode.c'}
        $kernel65=if($Reference){"src/apps/games/raycast/$Kernel.c"}else{"src/platform/6502/app/raycast_${Kernel}_6502.s"}
        $kernel80=if($Reference){"src/apps/games/raycast/$Kernel.c"}else{"src/platform/z80/app/raycast_${Kernel}_z80.asm"}
        if($Kernel -eq 'arithmetic' -and !$Reference){$kernel80='tests/games/raycast/reciprocal_candidate_z80.asm'}
        if($Kernel -eq 'wall' -and !$Reference){$kernel65=@($kernel65,'src/platform/6502/app/raycast_even_fill_6502.s');$kernel80=@($kernel80,'src/platform/z80/app/raycast_fill_z80.asm')}
    }
    $args65=@('--cpu','65C02','-t','none','--static-locals','-Os','-D_6502','-DJRE8BOS_APP','-Isrc/apps/common','-Isrc/include',
        'src/platform/6502/app/transient_start.s')+@($kernel65)+$common+$defines+$asm65Options+@('-C','src/platform/6502/app/transient.cfg','-m',"$root/6502.map",'-vm','-o',"$root/6502.COM")
    if((Invoke-Cc65Build -Compiler (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool cc65 -Command cl65) -CompilerArguments $args65 -BaseDirectory $repo)){throw 'Native 6502 probe build failed'}
    $args80=@('+z80','--no-crt','-SO3','--opt-code-size','-D_Z80','-DJRE8BOS_APP','-Isrc/apps/common','-Isrc/include','src/platform/z80/app/transient_memory.asm','src/platform/z80/app/transient_start.asm','src/platform/z80/common/io_z80.asm')+@($kernel80)+$common+$defines+$streamOptions+@('-bn',"$root/z80.COM",'-m')
    & (Resolve-ToolchainTool -ToolRoot $ToolRoot -Tool z88dk -Command zcc) @args80
    if($LASTEXITCODE){throw 'Native Z80 probe build failed'}
    $exe=Build-HostGuestHarness -Source tests/games/raycast/guest.c -Destination "$root/guest.exe"
    foreach($cpu in @('6502','z80')) {& $exe $mode $cpu "$root/$cpu.COM" "$root/$cpu.map";if($LASTEXITCODE){throw "Native $cpu $Kernel probe failed"}}
} finally {Pop-Location}
