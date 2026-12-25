param([ValidateSet('6502','z80','all')][string]$Cpu='all',[switch]$SkipBuild,[switch]$HostOnly,[ValidateRange(-2,20)][int]$Case=-1,[ValidateSet(1,2,4)][int]$SectorsPerCluster=4)
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/toolchain.ps1')
Push-Location $repo
try {
    if($HostOnly){& ./tests/sd_upload/client.ps1;return}
    $cpus=if($Cpu -eq 'all'){@('6502','z80')}else{@($Cpu)}
    if(!$SkipBuild) {
        $make=Resolve-ToolchainTool -Tool make -Command make
        foreach($board in $cpus) {
            $ErrorActionPreference='Continue'
            & $make "app_${board}_SDRECV"
            $result=$LASTEXITCODE; $ErrorActionPreference='Stop'
            if($result){throw "$board SDRECV build failed"}
        }
    }
    $root=Join-Path $repo ('output/tests/sd-upload/'+[guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force $root | Out-Null
    $exe=Build-HostGuestHarness -Source tests/sd_upload/guest.c -Destination (Join-Path $root 'guest.exe')
    foreach($board in $cpus) {
        $run=Join-Path $root $board; $sd=Join-Path $run 'sd'
        New-Item -ItemType Directory -Force "$sd/OS","$sd/UTILS" | Out-Null
        Copy-Item "output/$board/system.bin" "$sd/SYSTEM.BIN"
        Copy-Item "output/$board/stage0.bin" "$sd/STAGE0.BIN"
        Copy-Item "output/$board/ECHO.COM" "$sd/OS/ECHO.COM"
        Copy-Item "output/$board/SDRECV.COM" "$sd/UTILS/SDRECV.COM"
        [IO.File]::WriteAllBytes("$sd/OLD.BIN",[Text.Encoding]::ASCII.GetBytes('original'))
        [IO.File]::WriteAllBytes("$sd/LOCK.BIN",[Text.Encoding]::ASCII.GetBytes('locked'))
        $image=Join-Path $run 'sd.img'
        & ./scripts/build/create_sd_image.ps1 -Source $sd -Destination $image -SectorsPerCluster $SectorsPerCluster | Out-Null
        $bytes=[IO.File]::ReadAllBytes($image)
        $rootOffset=([BitConverter]::ToUInt16($bytes,14)+$bytes[16]*[BitConverter]::ToUInt16($bytes,22))*512
        $found=$false
        for($offset=$rootOffset;$offset -lt $rootOffset+[BitConverter]::ToUInt16($bytes,17)*32;$offset+=32) {
            if([Text.Encoding]::ASCII.GetString($bytes,$offset,11) -eq 'LOCK    BIN'){$bytes[$offset+11]=33;$found=$true;break}
        }
        if(!$found){throw 'Read-only fixture missing'}
        [IO.File]::WriteAllBytes($image,$bytes)
        $before=(Get-FileHash -LiteralPath $image).Hash
        Push-Location $run
        try {
            & $exe $board (Join-Path $repo "output/rom/$board/rom_burn.bin") $image $Case
            if($LASTEXITCODE){throw "$board SD upload integration failed"}
        } finally {Pop-Location}
        if((Get-FileHash -LiteralPath $image).Hash -ne $before){throw 'Guest modified the immutable base SD fixture'}
    }
    Write-Output "SD upload evidence: $root"
} finally {Pop-Location}
