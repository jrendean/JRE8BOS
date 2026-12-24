param(
    [ValidateSet("6502", "z80", "all")]
    [string]$Platform = "all",
    [string]$OutDir = "output",
    [string]$StageLoad6502 = "0x1000",
    [string]$ResidentLoad6502 = "0x8100",
    [string]$StageLoadZ80 = "0xE700",
    [string]$SystemOrgZ80 = "33792",
    [string]$AppComs = ""
)

$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot 'build_numbers.ps1')

function Assert-Ok($condition, $message) {
    if (-not $condition) {
        Write-Error $message
        exit 1
    }
}

function File-Length($path) {
    Assert-Ok (Test-Path -LiteralPath $path) "Missing required artifact: $path"
    return (Get-Item -LiteralPath $path).Length
}

function Read-Segments($mapPath) {
    Assert-Ok (Test-Path -LiteralPath $mapPath) "Missing map file: $mapPath"
    $segments = @{}
    foreach ($line in Get-Content -LiteralPath $mapPath) {
        if ($line -match '^\s*([A-Z0-9_]+)\s+([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{6})\s+([0-9A-Fa-f]{6})\s+') {
            $segments[$matches[1]] = @{
                Start = [Convert]::ToInt32($matches[2], 16)
                End = [Convert]::ToInt32($matches[3], 16)
                Size = [Convert]::ToInt32($matches[4], 16)
            }
        }
    }
    return $segments
}

function Read-Symbols($mapPath) {
    Assert-Ok (Test-Path -LiteralPath $mapPath) "Missing map file: $mapPath"
    $symbols = @{}
    foreach ($line in Get-Content -LiteralPath $mapPath) {
        if ($line -match '^\s*([A-Za-z0-9_]+)\s*=\s*\$([0-9A-Fa-f]{4})\s*;') {
            $symbols[$matches[1]] = [Convert]::ToInt32($matches[2], 16)
        }
    }
    return $symbols
}

function Require-Segment($segments, $name, $mapPath) {
    Assert-Ok $segments.ContainsKey($name) "Missing segment $name in $mapPath"
    return $segments[$name]
}

function Require-Symbol($symbols, $name, $mapPath) {
    Assert-Ok $symbols.ContainsKey($name) "Missing symbol $name in $mapPath"
    return $symbols[$name]
}

function Assert-Range-Before($name, $start, $length, $limit) {
    $end = $start + $length - 1
    Assert-Ok ($length -ge 0) "$name has invalid length $length"
    Assert-Ok ($start + $length -le $limit) ("{0} range `${1:X4}-`${2:X4} crosses limit `${3:X4}" -f $name, $start, $end, $limit)
}

function Assert-No-Overlap($leftName, $leftStart, $leftEnd, $rightName, $rightStart, $rightEnd) {
    Assert-Ok (($leftEnd -lt $rightStart) -or ($leftStart -gt $rightEnd)) ("{0} range `${1:X4}-`${2:X4} overlaps {3} range `${4:X4}-`${5:X4}" -f $leftName, $leftStart, $leftEnd, $rightName, $rightStart, $rightEnd)
}

function Validate-App-Sizes($dir, $maxBytes) {
    $expected = @($AppComs -split '\s+' | Where-Object { $_ })
    foreach ($name in $expected) {
        $path = Join-Path $dir $name
        $length = File-Length $path
        Assert-Ok ($length -le $maxBytes) ("{0} is {1} bytes, max {2}" -f $path, $length, $maxBytes)
    }
}

function Validate-App-Overlays($dir,[int]$cpu,[switch]$Editor,[switch]$Settings,[switch]$Pcm,[string]$EditorName='VI') {
    $roles=if($Pcm) { @(@('FPICK.OVL',13,2),@('PCMGAIN.OVL',14,2)) }
           elseif($Settings) { @(@('GAMECFG.OVL',10,2),@('FWRITE.OVL',2,4)) }
           elseif($Editor) { @(@(("$EditorName.OVL"),$(if($EditorName -eq 'VI'){8}else{11}),4),@('ELIB.OVL',12,4),@('FWRITE.OVL',2,4),@('FPICK.OVL',13,2)) }
           else { @(@('BASIC.OVL',1,10),@('BASICIO.OVL',3,4),@('BASICSTR.OVL',4,4),@('BASICMEM.OVL',5,4),@('BASICCTL.OVL',6,4),@('BASICDEV.OVL',7,4),@('BASICFIL.OVL',9,4),@('FWRITE.OVL',2,2)) }
    if($Editor -and $EditorName -eq 'EDIT') {$roles+=@(@('EDIALOG.OVL',17,4),@('EPROMPT.OVL',18,4))}
    foreach($role in $roles) {
        $path=Join-Path $dir $role[0]
        Assert-Ok (Test-Path -LiteralPath $path) "Missing app overlay: $path"
        $data=[IO.File]::ReadAllBytes($path)
        Assert-Ok ($data.Length -ge 20) "Truncated overlay header: $path"
        Assert-Ok ([Text.Encoding]::ASCII.GetString($data,0,4) -eq 'J8OV' -and $data[4] -eq $(if($role[1] -eq 2 -or $role[1] -in @(13,14) -or $Settings){12}elseif($Editor){16}else{17}) -and $data[5] -eq $cpu -and $data[6] -eq $role[1] -and !$data[7]) "Incompatible overlay header: $path"
        $words=@(); foreach($at in @(8,10,12,14,16,18)) { $words+=([int]$data[$at]+256*[int]$data[$at+1]) }
        $base=$words[0]; $size=$words[1]; $api=$words[2]; $bss=$words[3]; $bssSize=$words[4]
        $expectedBase=if($role[1] -ge 13){0x1000}else{0x4200};$limit=if($role[1] -ge 13){0x2600}else{0x7D00}
        Assert-Ok ($base -eq $expectedBase -and $size -gt 0 -and $data.Length -eq $size+20 -and $base+$size -le $limit) "Invalid overlay payload bounds: $path"
        Assert-Ok ($api -ge $base -and $api+$role[2] -le $base+$size -and $bss -ge $base+$size -and $bss+$bssSize -le $limit) "Invalid overlay API/BSS/stack bounds: $path"
        if($role[1] -eq 14) {
            $pointer=20+$api-$base
            Assert-Ok ($data[$pointer] -eq 0 -and $data[$pointer+1] -eq 17 -and $bssSize -eq 0) 'PCM gain API must describe immutable maps at $1100'
        }
        $crc=0xFFFF
        for($i=0;$i -lt $data.Length;$i++) {
            if($i -eq 18 -or $i -eq 19) { continue }
            $crc=$crc -bxor ([int]$data[$i] -shl 8)
            for($bit=0;$bit -lt 8;$bit++) {
                $mask=if($crc -band 0x8000){0x1021}else{0}
                $crc=(($crc -shl 1) -bxor $mask) -band 0xFFFF
            }
        }
        Assert-Ok ($crc -eq $words[5]) "Overlay CRC mismatch: $path"
    }
}
function Validate-Sieve-Workspace($mapPath) {
    $text=Get-Content -LiteralPath $mapPath -Raw
    $symbol=[regex]::Match($text,'_app_sieve_flags\s+(?:=\s*\$)?([0-9A-Fa-f]{4,6})\b')
    Assert-Ok $symbol.Success 'Missing SIEVE bitmap'
    $address=[Convert]::ToInt32($symbol.Groups[1].Value,16)
    Assert-Ok ($address -ge 0x2D00 -and $address+4096 -le 0x4000) 'SIEVE bitmap escaped low initialized RAM'
}

function Validate-Resource-Workspace($mapPath) {
    $text=Get-Content -LiteralPath $mapPath -Raw
    $match=[regex]::Match($text,'_app_resource_workspace\s+(?:=\s*\$)?([0-9A-Fa-f]{4,6})\b')
    Assert-Ok $match.Success "Missing native resource workspace in $mapPath"
    $address=[Convert]::ToInt32($match.Groups[1].Value,16)
    Assert-Ok ($address -ge 0x2D00 -and $address+128 -le 0x4000) 'Native resource workspace overlaps mapped bank window'
    $song=[regex]::Match($text,'_modplay_song\s+(?:=\s*\$)?([0-9A-Fa-f]{4,6})\b')
    if($song.Success) {
        $songAddress=[Convert]::ToInt32($song.Groups[1].Value,16)
        Assert-Ok (($songAddress -band 255) -eq 0) 'Native Z80 PCM cache storage is not page aligned'
        # Immutable gains are independently checked in PCMGAIN.OVL at $1100.
    }
    foreach($name in @('_app_resource_part_loader_end','_app_resource_file_loader_end','_modplay_song_end')) {
        $marker=[regex]::Match($text,[regex]::Escape($name)+'\s+(?:=\s*\$)?([0-9A-Fa-f]{4,6})\b')
        Assert-Ok $marker.Success "Missing native loader marker $name"
        $end=[Convert]::ToInt32($marker.Groups[1].Value,16)
        Assert-Ok ($end -ge 0x2D00 -and $end -lt 0x4000) 'Native loader state overlaps mapped bank window'
    }
}

function Validate-6502-App-Maps($dir) {
    $expected = @($AppComs -split '\s+' | Where-Object { $_ })
    $stackTop = 0x7F00
    $minStackMargin = 0x0200
    foreach ($name in $expected) {
        $base = [IO.Path]::GetFileNameWithoutExtension($name)
        $mapPath = Join-Path $dir ($base + ".map")
        $segments = Read-Segments $mapPath
        if($name -eq 'MODPLAY.COM') {Validate-Resource-Workspace $mapPath;Validate-App-Overlays $dir 1 -Pcm}
        if($name -eq 'SIEVE.COM') {Validate-Sieve-Workspace $mapPath}
        $startup = Require-Segment $segments "STARTUP" $mapPath
        $imageEnd = $startup.End
        Assert-Ok ($startup.Start -eq 0x2D00) ("6502 {0} STARTUP starts at `${1:X4}, expected `$2D00" -f $name, $startup.Start)
        foreach ($segmentName in @("CODE", "RODATA", "DATA", "BSS")) {
            if ($segments.ContainsKey($segmentName)) {
                $imageEnd = [Math]::Max($imageEnd, $segments[$segmentName].End)
            }
        }
        if ($segments.ContainsKey("BSS")) {
            Assert-Ok ($segments["BSS"].End -lt 0x7F00) ("6502 {0} BSS ends at `${1:X4}, crossing app guard page" -f $name, $segments["BSS"].End)
        }
        $stackMargin = $stackTop - $imageEnd - 1
        Assert-Ok ($stackMargin -ge $minStackMargin) ("6502 {0} leaves only {1} bytes before app stack/guard `$7F00; minimum is {2}" -f $name, $stackMargin, $minStackMargin)
        if($name -eq 'GAMECFG.COM') {
            Assert-Ok ($imageEnd -lt 0x4000) 'GAMECFG frontend overlaps the writer overlay window'
            Validate-App-Overlays $dir 1 -Settings
        } elseif($name -in @('VI.COM','EDIT.COM')) {
            Assert-Ok ($imageEnd -lt 0x4000 -and $segments['BSS'].End -lt 0x4000) 'Editor fixed frontend/buffers overlap the bank window'
            Validate-App-Overlays $dir 1 -Editor -EditorName ($name.Split('.')[0])
        } elseif($name -eq 'BASIC.COM') {
            Assert-Ok ($imageEnd -lt 0x4000 -and $segments['BSS'].End -lt 0x4000) 'BASIC fixed frontend/buffers overlap the bank window'
            Validate-App-Overlays $dir 1
        }
    }
}

function Validate-Z80-App-Maps($dir) {
    $expected = @($AppComs -split '\s+' | Where-Object { $_ })
    foreach ($name in $expected) {
        $base = [IO.Path]::GetFileNameWithoutExtension($name)
        $mapPath = Join-Path $dir ($base + ".map")
        $symbols = Read-Symbols $mapPath
        $head = Require-Symbol $symbols "__head" $mapPath
        $tail = Require-Symbol $symbols "__tail" $mapPath
        $bss = Require-Symbol $symbols "__BSS_head" $mapPath
        if($name -eq 'SIEVE.COM') {Validate-Sieve-Workspace $mapPath}
        if($name -eq 'MODPLAY.COM') {
            Validate-Resource-Workspace $mapPath
            Validate-App-Overlays $dir 2 -Pcm
            $strings=Require-Symbol $symbols '__rocode_crt_common_tail' $mapPath
            Assert-Ok ($strings -le $bss) 'MODPLAY initialized strings lie after BSS and would not be loaded'
            $helpers=Require-Symbol $symbols '__code_l_tail' $mapPath
            Assert-Ok ($helpers -le $bss) 'MODPLAY compiler helpers lie after BSS and would not be loaded'
        }
        Assert-Ok ($head -eq 0x2D00) ("Z80 {0} image starts at `${1:X4}, expected `$2D00" -f $name, $head)
        if($name -eq 'GAMECFG.COM') {
            Assert-Ok ($bss -ge $head -and $tail -le 0x4000) 'GAMECFG frontend overlaps the writer overlay window'
            Validate-App-Overlays $dir 2 -Settings
        } elseif($name -in @('VI.COM','EDIT.COM')) {
            Assert-Ok ($bss -ge $head -and $tail -le 0x4000) 'Editor fixed frontend/buffers overlap the bank window'
            Validate-App-Overlays $dir 2 -Editor -EditorName ($name.Split('.')[0])
        } elseif($name -eq 'BASIC.COM') {
            Assert-Ok ($bss -ge $head -and $tail -le 0x4000) 'BASIC fixed frontend/buffers overlap the bank window'
            Validate-App-Overlays $dir 2
        } else {
            Assert-Ok ($bss -eq 0x7800) ("Z80 {0} BSS starts at `${1:X4}, expected `$7800" -f $name, $bss)
        }
        Assert-Ok ($tail -le 0x8000) ("Z80 {0} image tail `${1:X4} crosses transient window top `$8000" -f $name, $tail)
        if ($name -eq "BANK.COM") {
            # High BSS backups are valid after the byte accessor unmaps before
            # publishing. The raw accessor code and port primitive must be low.
            # BANK links this transport before its command module; _help bounds
            # that complete prefix, including compiler-generated local helpers.
            $prefixEnd=Require-Symbol $symbols '_help' $mapPath
            Assert-Ok ($prefixEnd -gt 0x2D00 -and $prefixEnd -lt 0x4000) 'BANK raw transport prefix overlaps the mapped window'
            foreach($symbol in @('_app_platform_bank_write_control','_app_platform_bank_control_value',
                                  '_app_platform_bank_flat','_app_platform_bank_read_byte',
                                  '_app_platform_bank_write_byte','_app_platform_bank_read',
                                  '_app_platform_bank_file_read','_z80_io_write_asm')) {
                $address=Require-Symbol $symbols $symbol $mapPath
                Assert-Ok ($address -ge 0x2D00 -and $address -lt $prefixEnd) "BANK mapped-access helper escaped its low prefix: $symbol"
            }
        }
    }
}

function Validate-6502 {
    $stageLoad = Convert-BuildNumber $StageLoad6502
    $residentLoad = Convert-BuildNumber $ResidentLoad6502
    $dir = Join-Path $OutDir "6502"
    $romDir = Join-Path (Join-Path $OutDir "rom") "6502"

    $romMap = Join-Path $romDir "rom.map"
    $romSegments = Read-Segments $romMap
    $data = Require-Segment $romSegments "DATA" $romMap
    $bss = Require-Segment $romSegments "BSS" $romMap
    $romRamEnd = [Math]::Max($data.End, $bss.End)
    $stackMargin = $stageLoad - $romRamEnd - 1
    Assert-Ok ($stackMargin -ge 0x0400) ("6502 ROM stack margin is only {0} bytes between `${1:X4} and stage load/stack `${2:X4}; minimum is 1024" -f $stackMargin, $romRamEnd, $stageLoad)

    $stagePath = Join-Path $dir "stage0.bin"
    $stageLength = File-Length $stagePath
    Assert-Range-Before "6502 STAGE0.BIN" $stageLoad $stageLength 0x7000
    Assert-Ok ($stageLoad -ge 0x1000) ("6502 STAGE0 load `${0:X4} leaves too little ROM stack margin policy space" -f $stageLoad)
    Assert-Ok (0x7000 -ge ($stageLoad + $stageLength)) "6502 handoff parameter page overlaps STAGE0.BIN"
    Assert-Ok (0x7010 -ge ($stageLoad + $stageLength)) "6502 handoff sector list overlaps STAGE0.BIN"

    $stageMap = Join-Path $dir "stage0.map"
    $stageSegments = Read-Segments $stageMap
    $startup = Require-Segment $stageSegments "STARTUP" $stageMap
    Assert-Ok ($startup.Start -eq $stageLoad) ("6502 STAGE0 STARTUP starts at `${0:X4}, expected `${1:X4}" -f $startup.Start, $stageLoad)
    $stageBss = Require-Segment $stageSegments "BSS" $stageMap
    Assert-Ok ($stageBss.End -lt 0x7000) ("6502 STAGE0 BSS ends at `${0:X4}, crossing sector-list workspace" -f $stageBss.End)

    $systemLength = File-Length (Join-Path $dir "system.bin")
    $systemRoundedLength = (($systemLength + 511) -band (-bnot 511))
    Assert-Range-Before "6502 SYSTEM.BIN" $residentLoad $systemLength 0xFE00
    $systemFullSectorLength = $systemLength - ($systemLength % 512)
    Assert-Range-Before "6502 SYSTEM.BIN direct full-sector load" $residentLoad $systemFullSectorLength 0xFE00
    Assert-Ok (($systemLength % 512) -ne 0 -or ($residentLoad + $systemRoundedLength) -le 0xFE00) "6502 SYSTEM.BIN has a full final sector crossing the `$FE00 I/O page"
    $residentLoadEnd = $residentLoad + $systemRoundedLength - 1
    foreach ($segmentName in @("STARTUP", "CODE", "RODATA", "DATA", "BSS", "HIGHBSS")) {
        if ($stageSegments.ContainsKey($segmentName)) {
            Assert-No-Overlap ("6502 STAGE0 " + $segmentName) $stageSegments[$segmentName].Start $stageSegments[$segmentName].End "SYSTEM.BIN sector load" $residentLoad $residentLoadEnd
        }
    }
    $sysMap = Join-Path $dir "sys.map"
    $sysSegments = Read-Segments $sysMap
    $sysStartup = Require-Segment $sysSegments "STARTUP" $sysMap
    Assert-Ok ($sysStartup.Start -eq $residentLoad) ("6502 SYSTEM STARTUP starts at `${0:X4}, expected `${1:X4}" -f $sysStartup.Start, $residentLoad)
    $highBss = Require-Segment $sysSegments "HIGHBSS" $sysMap
    Assert-Ok ($highBss.Start -ge 0x2600 -and $highBss.End -le 0x2BFF) ("6502 HIGHBSS `${0:X4}-`${1:X4} outside `$2600-`$2BFF" -f $highBss.Start, $highBss.End)
    Assert-Ok ($highBss.End -lt 0x2D00) ("6502 HIGHBSS `${0:X4}-`${1:X4} overlaps transient load `$2D00" -f $highBss.Start, $highBss.End)
    Assert-Ok (0x8000 -ge 0x7F00 -and 0x80FF -lt $residentLoad) "6502 OS vector/cache page overlaps transient or system image"
    Assert-Ok (0x8078 -ge 0x8000 -and 0x807A -le 0x80FF) "6502 OS call gate is outside OS page"
    Assert-Ok (0x8080 -ge 0x8000 -and 0x80EF -le 0x80FF) "6502 transient command/cache metadata is outside OS page"

    Validate-App-Sizes $dir 0x5200
    Validate-6502-App-Maps $dir
    Write-Host ("6502 memory validation ok: ROM stack margin {0} bytes" -f $stackMargin)
}

function Validate-Z80 {
    $stageLoad = Convert-BuildNumber $StageLoadZ80
    $systemOrg = Convert-BuildNumber $SystemOrgZ80
    $dir = Join-Path $OutDir "z80"

    $systemLength = File-Length (Join-Path $dir "system.bin")
    $systemRoundedLength = (($systemLength + 511) -band (-bnot 511))
    Assert-Range-Before "Z80 SYSTEM.BIN sector load" $systemOrg $systemRoundedLength 0xF800
    $sysMap = Join-Path $dir "system.map"
    $sysSymbols = Read-Symbols $sysMap
    $systemBss = Require-Symbol $sysSymbols "__BSS_head" $sysMap
    $systemTail = Require-Symbol $sysSymbols "__tail" $sysMap
    $systemBssEnd = Require-Symbol $sysSymbols "__BSS_UNINITIALIZED_head" $sysMap
    Assert-Ok ($systemTail -eq $systemBssEnd) 'Z80 system has initialized sections after BSS; declare library sections before BSS'
    Assert-Ok ($systemBss -eq 0x2600) ("Z80 system BSS starts at `${0:X4}, expected `$2600" -f $systemBss)
    Assert-Ok ($systemTail -le 0x2C00) ("Z80 system BSS/data tail `${0:X4} overlaps guard/transient area at `$2C00" -f $systemTail)
    Assert-Ok (0xFD00 -ge 0xF800 -and 0xFE8F -lt 0xFF00) "Z80 OS vector/call/command/cache pages outside high-state area"
    Assert-Ok (0xFD80 -ge 0xFD00 -and 0xFD82 -le 0xFDFF) "Z80 OS call gate is outside OS vector page"
    Assert-Ok (0xFE00 -ge 0xFE00 -and 0xFE8F -le 0xFEFF) "Z80 transient command/cache metadata is outside expected page"

    $stageLength = File-Length (Join-Path $dir "stage0.bin")
    Assert-Range-Before "Z80 STAGE0.BIN" $stageLoad $stageLength 0xFC00
    Assert-Ok (0x88CF -lt $stageLoad) "Z80 handoff sector list overlaps STAGE0.BIN"
    $tailStart = $stageLoad -band (-bnot 511)
    $tailBytes = [Math]::Max(0, ($systemOrg + $systemRoundedLength) - $tailStart)
    Assert-Ok ($tailBytes -le (0xF800 - $tailStart)) ("Z80 stage0 tail copy needs {0} bytes, max {1}" -f $tailBytes, (0xF800 - $tailStart))

    Validate-App-Sizes $dir 0x4B00
    Validate-Z80-App-Maps $dir
    Write-Host "Z80 memory validation ok"
}

# The C vector and both BDOS version replies must advertise the same capability.
$repoRoot=Split-Path $PSScriptRoot -Parent
$header=Get-Content (Join-Path $repoRoot 'src/include/os.h') -Raw
$abi=[regex]::Match($header,'#define OS_ABI_VERSION 0x([0-9A-Fa-f]+)')
Assert-Ok $abi.Success 'Missing C OS ABI version'
foreach($relative in @('src/platform/6502/sys/os_call_entry.s','src/platform/z80/sys/os_call_entry.asm')) {
    $entry=Get-Content (Join-Path $repoRoot $relative) -Raw
    $version=[regex]::Match($entry,'OS_ABI_VERSION\s+(?:=|EQU)\s+(?:0x|\$)([0-9A-Fa-f]+)')
    Assert-Ok ($version.Success -and $version.Groups[1].Value -eq $abi.Groups[1].Value) "OS ABI reply mismatch in $relative"
}

if ($Platform -eq "6502" -or $Platform -eq "all") {
    Validate-6502
}

if ($Platform -eq "z80" -or $Platform -eq "all") {
    Validate-Z80
}
