param([string]$OutDir='output', [Parameter(Mandatory=$true)][string]$CsvPath,
      [string]$AppComs='')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot '../common/build_maps.ps1')
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$root=if([IO.Path]::IsPathRooted($OutDir)){$OutDir}else{Join-Path $repo $OutDir}
$expected=@($AppComs -split '\s+' | Where-Object {$_})
function Map-Range($path,$cpu) {
    if($cpu -eq '6502') {
        $s=Read-Segments $path
        if(!$s.ContainsKey('BSS')){throw "Missing BSS in $path"}
        $high=if($s.ContainsKey('HIGHBSS')){$s.HIGHBSS.Size}else{0}
        $bssStart=$s.BSS.Start;$bssBytes=$s.BSS.Size
        if($s.ContainsKey('RC_COLUMN')) {
            $bssStart=[Math]::Min($bssStart,$s.RC_COLUMN.Start)
            $bssBytes=[Math]::Max($s.BSS.Start+$s.BSS.Size,$s.RC_COLUMN.Start+$s.RC_COLUMN.Size)-$bssStart
        }
        $code=0;$rodata=0;$data=0
        foreach($name in @('CODE','STARTUP','BANKCODE')) {if($s.ContainsKey($name)){$code+=$s[$name].Size}}
        if($s.ContainsKey('RODATA')){$rodata=$s.RODATA.Size}
        foreach($name in @('DATA','BANKDATA')) {if($s.ContainsKey($name)){$data+=$s[$name].Size}}
        return @{ BssStart=$bssStart;BssBytes=$bssBytes;HighBss=$high;Code=$code;ROData=$rodata;Data=$data }
    }
    $s=Read-Symbols $path
    foreach($name in @('__BSS_head','__BSS_UNINITIALIZED_head')) {
        if(!$s.ContainsKey($name)){throw "Missing $name in $path"}
    }
    $code=0;$rodata=0;$data=0
    foreach($name in $s.Keys) {
        if($name -match '^__code_.+_size$'){$code+=$s[$name]}
        elseif($name -match '^__(rodata|rocode)_.+_size$'){$rodata+=$s[$name]}
        elseif($name -match '^__data_.+_size$'){$data+=$s[$name]}
    }
    return @{BssStart=$s.__BSS_head;BssBytes=$s.__BSS_UNINITIALIZED_head-$s.__BSS_head;HighBss=0;Code=$code;ROData=$rodata;Data=$data}
}
$rows=@(foreach($cpu in @('6502','z80')) {
    $dir=Join-Path $root $cpu
    foreach($name in $expected){if(!(Test-Path -LiteralPath (Join-Path $dir $name))){throw "Missing selected COM: $cpu/$name"}}
    foreach($file in Get-ChildItem -LiteralPath $dir -File | Where-Object {($_.Extension -eq '.COM' -and (!$expected.Count -or $_.Name -in $expected)) -or $_.Extension -eq '.OVL' -or $_.Name -in @('system.bin','stage0.bin')} | Sort-Object Name) {
        $imageBytes=$file.Length;$bssStart=0;$bssBytes=0;$highBss=0
        if($file.Extension -eq '.OVL') {
            $data=[IO.File]::ReadAllBytes($file.FullName)
            if($data.Length -lt 20 -or [Text.Encoding]::ASCII.GetString($data,0,4) -ne 'J8OV'){throw "Invalid overlay: $file"}
            $load=[BitConverter]::ToUInt16($data,8);$imageBytes=[BitConverter]::ToUInt16($data,10)
            $bssStart=[BitConverter]::ToUInt16($data,14);$bssBytes=[BitConverter]::ToUInt16($data,16)
            if($data.Length -ne $imageBytes+20){throw "Invalid overlay size: $file"}
            $maps=@(Get-ChildItem -LiteralPath $dir -Recurse -Filter ($file.BaseName+'.map') -File | Sort-Object FullName)
            if(!$maps.Count){throw "Missing overlay map: $file"}
            $state=$null
            foreach($candidate in $maps) {
                # BASIC.map at the CPU root describes BASIC.COM, not BASIC.OVL.
                $decoded=Map-Range $candidate.FullName $cpu
                if($decoded.BssStart -eq $bssStart -and $decoded.BssBytes -eq $bssBytes){$state=$decoded;break}
            }
            if(!$state){throw "Overlay map/header disagree: $file"}
            $limit=if($load -eq 0x1000){0x2600}else{0x7D00}
        } else {
            $mapName=if($file.Name -eq 'system.bin' -and $cpu -eq '6502'){'sys'}else{$file.BaseName}
            $state=Map-Range (Join-Path $dir "$mapName.map") $cpu
            $bssStart=$state.BssStart;$bssBytes=$state.BssBytes;$highBss=$state.HighBss
            if($file.Name -eq 'system.bin') {
                $load=if($cpu -eq '6502'){0x8100}else{0x8400}
                $limit=if($cpu -eq '6502'){0xFE00}else{0xF800}
            } elseif($file.Name -eq 'stage0.bin') {
                $load=if($cpu -eq '6502'){0x1000}else{0xE700}
                $limit=if($cpu -eq '6502'){0x7000}else{0xFC00}
            } else {
                $load=0x2D00
                $limit=if($file.BaseName -in @('BASIC','EDIT','VI','GAMECFG')){0x4000}else{0x7D00}
            }
        }
        $imageEnd=$load+$imageBytes
        # Code and BSS have separate windows on several profiles. Do not count
        # low BSS as space reclaimed from the high resident image.
        $stateLimit=$limit
        if($file.Name -eq 'system.bin') {$stateLimit=if($cpu -eq '6502'){0x1000}else{0x2C00}}
        elseif($file.Name -eq 'stage0.bin') {$stateLimit=if($cpu -eq '6502'){0x1000}else{0xFD00}}
        elseif($file.Extension -eq '.COM' -and $cpu -eq 'z80' -and $limit -ne 0x4000) {$limit=0x7800;$stateLimit=0x8000}
        $stateEnd=$bssStart+$bssBytes
        [pscustomobject]@{CPU=$cpu;Artifact=$file.Name;ImageBytes=$imageBytes;CodeSectionBytes=$state.Code;RODataSectionBytes=$state.ROData;DataSectionBytes=$state.Data;BSSBytes=$bssBytes;HighBSSBytes=$highBss;LoadAddress=$load;BSSAddress=$bssStart;ImageEnd=$imageEnd;StateEnd=$stateEnd;ImageLimit=$limit;StateLimit=$stateLimit;ImageHeadroom=$limit-$imageEnd;StateHeadroom=$stateLimit-$stateEnd;SHA256=(Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash}
    }
    $rom=Join-Path $root "rom/$cpu/rom_burn.bin"
    $map=Join-Path $root "rom/$cpu/rom.map"
    $state=Map-Range $map $cpu
    [pscustomobject]@{CPU=$cpu;Artifact='ROM';ImageBytes=(Get-Item -LiteralPath $rom).Length;CodeSectionBytes=$state.Code;RODataSectionBytes=$state.ROData;DataSectionBytes=$state.Data;BSSBytes=$state.BssBytes;HighBSSBytes=$state.HighBss;LoadAddress=0;BSSAddress=$state.BssStart;ImageEnd=32768;StateEnd=$state.BssStart+$state.BssBytes;ImageLimit=32768;StateLimit=$null;ImageHeadroom=0;StateHeadroom=$null;SHA256=(Get-FileHash -LiteralPath $rom -Algorithm SHA256).Hash}
})
$destination=if([IO.Path]::IsPathRooted($CsvPath)){$CsvPath}else{Join-Path $repo $CsvPath}
New-Item -ItemType Directory -Force (Split-Path $destination -Parent) | Out-Null
$rows | Export-Csv -LiteralPath $destination -NoTypeInformation
Write-Output "Capacity inventory: $($rows.Count) images in $CsvPath (overlay headers excluded from payload)"
