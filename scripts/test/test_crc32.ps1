param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$AppRoot='output/experiments/crc32',
      [string]$Executable='output/emulator/msvc/jre8emu.exe')
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Push-Location $repo
try {
    $run=Join-Path $repo ('output/tests/crc32/'+[guid]::NewGuid().ToString('N'))
    $payload=New-Object byte[] 70000
    for($i=0;$i -lt $payload.Length;++$i){$payload[$i]=[byte]($i -band 255)}
    foreach($board in $Machine) {
        $root=Join-Path $run $board
        $staged=Join-Path $root 'sd'
        New-Item -ItemType Directory -Force $staged | Out-Null
        Copy-Item "output/sd/$board/*" $staged -Recurse
        Copy-Item "$AppRoot/$board/CRC32.COM" (Join-Path $staged 'UTILS')
        [IO.File]::WriteAllBytes((Join-Path $staged 'CHECK.TXT'),[Text.Encoding]::ASCII.GetBytes('123456789'))
        [IO.File]::WriteAllBytes((Join-Path $staged 'BIG.BIN'),$payload)
        [IO.File]::WriteAllBytes((Join-Path $staged 'EMPTY.TXT'),[byte[]]@())
        $image=Join-Path $root 'sd.img'
        & ./scripts/build/create_sd_image.ps1 -Source $staged -Destination $image | Out-Null
        $base=@('--machine',$board,'--rom',"output/rom/$board/rom_burn.bin",'--cpu-hz','10000000','--sd-image',$image)
        $state=Join-Path $root 'boot.state'
        & $Executable @base --cycles 120000000 --snapshot-out $state | Out-Null
        if($LASTEXITCODE){throw "$board CRC32 guest boot failed"}
        # ISO-HDLC published check and independent bytewise polynomial result.
        $cases=@(@('CHECK.TXT','CBF43926  CHECK.TXT'),@('BIG.BIN','634F3D0D  BIG.BIN'),
            @('EMPTY.TXT','00000000  EMPTY.TXT'),@('MISSING.TXT','CRC32:.*MISSING\.TXT'))
        foreach($case in $cases) {
            $inputFile=Join-Path $root ($case[0]+'.in')
            $capture=Join-Path $root ($case[0]+'.out')
            [IO.File]::WriteAllBytes($inputFile,[Text.Encoding]::ASCII.GetBytes("CRC32 $($case[0])`r"))
            $budget=if($case[0] -eq 'BIG.BIN'){'300000000'}else{'18000000'}
            & $Executable @base --snapshot-in $state --cycles $budget --serial-start-ms 12001 --serial-in $inputFile --serial-out $capture | Out-Null
            if($LASTEXITCODE -or (Get-Content $capture -Raw) -notmatch $case[1]){throw "$board CRC32 failed for $($case[0]): $capture"}
        }
        Write-Output "PASS $board CRC32 known value, 70,000-byte file, empty and missing files"
    }
    Write-Output "CRC32 captures: $run"
} finally { Pop-Location }
