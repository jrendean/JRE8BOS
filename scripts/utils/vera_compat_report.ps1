# Shared strict report parser/comparator. No serial device is opened here.
if(!('Jre8Bos.VeraFlash.Wire' -as [type])) {
    Add-Type -Path (Join-Path $PSScriptRoot 'vera_flash_transport.cs')
}
function ConvertFrom-VeraCompatReport([string]$Text) {
    $normalized=$Text.Replace("`r",'')
    $reportMatches=[regex]::Matches($normalized,'(?m)^VERACOMP1 BEGIN\n(?<body>(?:[^\n]*\n)*?)VERACOMP1 END (?<crc>[0-9A-F]{8})$')
    if($reportMatches.Count -ne 1) { throw 'Expected one complete VERACOMP1 report.' }
    $spec=New-Object 'Collections.Generic.List[object]'
    $spec.Add(@('META',3,@()))
    foreach($portIndex in 0..1) { $spec.Add(@('ADDR',4,@($portIndex))) }
    foreach($pageIndex in 0..63) { $spec.Add(@('BANK',6,@($pageIndex))) }
    foreach($portIndex in 0..1) {
        foreach($value in @(0,2,4,8,16,32,64,128,255)) { $spec.Add(@('HIGH',3,@($portIndex,$value))) }
        foreach($direction in 0..1) { foreach($step in 0..15) { $spec.Add(@('INC',6,@($portIndex,$direction,$step))) } }
    }
    foreach($value in @(0,2,4,6,16,32,48,54)) { $spec.Add(@('SPI',2,@($value))) }
    $spec.Add(@('RESTORE',8,@()))
    $lines=$reportMatches[0].Groups['body'].Value.TrimEnd("`n").Split("`n")
    if($lines.Count -ne $spec.Count) { throw 'Missing or extra compatibility records.' }
    $records=New-Object 'Collections.Generic.List[object]'
    $bytes=New-Object 'Collections.Generic.List[byte]'
    for($i=0;$i -lt $spec.Count;++$i) {
        $parts=$lines[$i].Split(' ')
        $expected=$spec[$i]
        if($parts[0] -cne $expected[0] -or $parts.Count -ne $expected[1]+1) { throw "Unexpected compatibility row $i" }
        $values=New-Object byte[] $expected[1]
        for($j=0;$j -lt $values.Length;++$j) {
            if($parts[$j+1] -cnotmatch '^[0-9A-F]{2}$') { throw "Invalid compatibility byte at row $i" }
            $values[$j]=[Convert]::ToByte($parts[$j+1],16)
        }
        for($j=0;$j -lt $expected[2].Count;++$j) {
            if($values[$j] -ne $expected[2][$j]) { throw "Out-of-order compatibility row $i" }
        }
        $bytes.AddRange($values)
        # PS 5.1 wraps New-Object byte[] with ETS Count/value properties when
        # serializing. Store plain numeric arrays for a stable JSON schema.
        $records.Add([pscustomobject]@{kind=$parts[0];values=[int[]]$values})
    }
    $crc='{0:X8}' -f [Jre8Bos.VeraFlash.Wire]::Crc($bytes.ToArray(),$bytes.Count)
    if($crc -cne $reportMatches[0].Groups['crc'].Value) { throw 'Compatibility report CRC32 mismatch.' }
    $meta=$records[0].values; $restore=$records[$records.Count-1].values
    if($meta[2] -gt 1) { throw 'Invalid increment-probe flag.' }
    $restored=$meta[0] -eq $restore[0] -and $meta[1] -eq $restore[1]
    foreach($portIndex in 0..1) { foreach($j in 0..2) {
        if($records[1+$portIndex].values[1+$j] -ne $restore[2+$portIndex*3+$j]) { $restored=$false }
    } }
    $lastBank=$records[66].values
    $version=if(($lastBank[1] -band 124) -and $lastBank[2] -eq 0x56){'{0}.{1}.{2}' -f $lastBank[3],$lastBank[4],$lastBank[5]}else{$null}
    return [pscustomobject]@{protocol=1;crc32=$crc;restored=$restored;increments=[bool]$meta[2];
        dcsel_mask=($lastBank[1] -band 126);version=$version;records=$records.ToArray()}
}
function Compare-VeraCompatReport($Reference,$Actual) {
    if($Reference.records.Count -ne $Actual.records.Count) { throw 'Incompatible report schemas.' }
    $differences=New-Object 'Collections.Generic.List[object]'
    if($Reference.increments -ne $Actual.increments) {
        $differences.Add([pscustomobject]@{row=0;kind='META';key=@();byte=2;reference=[int]$Reference.increments;actual=[int]$Actual.increments})
    }
    for($i=0;$i -lt $Reference.records.Count;++$i) {
        $left=$Reference.records[$i]; $right=$Actual.records[$i]
        if($left.kind -cne $right.kind -or $left.values.Count -ne $right.values.Count) { throw 'Incompatible report rows.' }
        # Initial address pointers and display/controller state are observations,
        # not fixed reset values. Ignore the selected address-port bit and VGA
        # field bit, but retain all controlled bank/mask/increment differences.
        $indices=switch($left.kind) {
            'BANK' { 1..5 }
            'HIGH' { @(2) }
            'INC' { if($Reference.increments -and $Actual.increments) { 3..5 } }
            'SPI' { @(1) }
        }
        foreach($j in $indices) {
            $a=[int]$left.values[$j]; $b=[int]$right.values[$j]
            if($left.kind -eq 'BANK') {
                if($j -eq 1) { $a=$a -band 126; $b=$b -band 126 }
                if($j -eq 2) {
                    if((([int]$left.values[0]*2) -band $Reference.dcsel_mask) -eq 0) { $a=$a -band 127 }
                    if((([int]$right.values[0]*2) -band $Actual.dcsel_mask) -eq 0) { $b=$b -band 127 }
                }
            }
            if($a -ne $b) { $differences.Add([pscustomobject]@{row=$i;kind=$left.kind;key=@($left.values[0..([Math]::Max(0,$j-1))]);byte=$j;reference=$a;actual=$b}) }
        }
    }
    return $differences.ToArray()
}
