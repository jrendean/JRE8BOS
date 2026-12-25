param([string]$InputRoot,[string]$OutDir)
$ErrorActionPreference='Stop'
$repoRoot=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$InputRoot){$InputRoot=Join-Path $repoRoot 'tests/fixtures/mod/local'}
if(!$OutDir){$OutDir=Join-Path $repoRoot 'output/tests/mod-inspect'}
$inputPath=(Resolve-Path -LiteralPath $InputRoot).Path
$outputPath=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutDir)
if($outputPath -eq $inputPath -or $outputPath.StartsWith($inputPath+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Reports must be outside the input corpus'}
New-Item -ItemType Directory -Force -Path $outputPath | Out-Null
function WordBE($bytes,$at){return [int]$bytes[$at]*256+[int]$bytes[$at+1]}
function FieldText($bytes,$at,$length){return ([Text.Encoding]::ASCII.GetString($bytes,$at,$length).Split([char]0)[0]).Trim()}
$records=@()
foreach($file in Get-ChildItem -LiteralPath $inputPath -Filter '*.mod' -File -Recurse | Sort-Object FullName){
    $bytes=[IO.File]::ReadAllBytes($file.FullName)
    $record=[ordered]@{File=$file.FullName.Substring($inputPath.Length+1);Bytes=$bytes.Length;SHA256=(Get-FileHash -LiteralPath $file.FullName).Hash;Status='unrecognized';Warnings=@()}
    if($bytes.Length -lt 1084){$record.Warnings+= 'Too short for a 31-sample MOD header'; $records += [pscustomobject]$record; continue}
    $record.Title=FieldText $bytes 0 20
    $record.Signature=[Text.Encoding]::ASCII.GetString($bytes,1080,4)
    if($record.Signature -ne 'M.K.'){$record.Warnings+='Only M.K. layout is inspected in this first pass'; $records += [pscustomobject]$record; continue}
    $record.Channels=4; $record.Orders=[int]$bytes[950]
    if($record.Orders -lt 1 -or $record.Orders -gt 128){$record.Warnings+='Invalid order count'; $records += [pscustomobject]$record; continue}
    $maximum=0; $allMaximum=0
    for($i=0;$i -lt 128;++$i){$order=[int]$bytes[952+$i]; if($i -lt $record.Orders -and $order -gt $maximum){$maximum=$order}; if($order -gt $allMaximum){$allMaximum=$order}}
    # Include unused order entries: some modules retain extra stored patterns.
    $record.ActivePatterns=$maximum+1; $record.StoredPatterns=$allMaximum+1
    $record.PatternBytes=$record.StoredPatterns*1024
    $samples=@(); $total=0; $largest=0; $nonempty=0; $looped=0
    for($i=0;$i -lt 31;++$i){
        $at=20+$i*30; $length=(WordBE $bytes ($at+22))*2
        $loopStart=(WordBE $bytes ($at+26))*2; $loopLength=(WordBE $bytes ($at+28))*2
        $tune=[int]$bytes[$at+24]; $volume=[int]$bytes[$at+25]
        if($volume -gt 64 -or $tune -gt 15){$record.Warnings+="Sample $($i+1): unusual volume/finetune"}
        if($length){++$nonempty}; if($length -gt $largest){$largest=$length}; $total+=$length
        if($length -and $loopLength -gt 2){++$looped; if($loopStart+$loopLength -gt $length){$record.Warnings+="Sample $($i+1): loop exceeds declared sample length"}}
        $samples += [pscustomobject]@{ID=$i+1;Name=(FieldText $bytes $at 22);Bytes=$length;Finetune=$tune;Volume=$volume;LoopStart=$loopStart;LoopBytes=$loopLength}
    }
    $record.SampleBytes=$total; $record.LargestSample=$largest; $record.NonemptySamples=$nonempty; $record.LoopedSamples=$looped
    $record.ExpectedBytes=1084+$record.PatternBytes+$total
    $record.TrailingBytes=$bytes.Length-$record.ExpectedBytes
    if($record.StoredPatterns -gt 128 -or $record.ExpectedBytes -gt $bytes.Length){$record.Status='truncated-or-invalid'; $record.Warnings+='Declared payload exceeds file or invalid pattern index'; $records += [pscustomobject]$record; continue}
    if($record.TrailingBytes){$record.Warnings+='Extra bytes after declared payload; originals preserved'; $record.TrailerHex=[BitConverter]::ToString($bytes,$record.ExpectedBytes,[Math]::Min(32,$record.TrailingBytes))}
    $effects=@{}; $extended=@{}; $periodMin=65535; $periodMax=0; $notes=0; $badSample=0
    for($at=1084;$at -lt 1084+$record.PatternBytes;$at+=4){
        $a=[int]$bytes[$at]; $b=[int]$bytes[$at+1]; $c=[int]$bytes[$at+2]; $d=[int]$bytes[$at+3]
        $instrument=($a -band 240) -bor ($c -shr 4); if($instrument -gt 31){++$badSample}
        $period=($a -band 15)*256+$b
        if($period){++$notes; if($period -lt $periodMin){$periodMin=$period}; if($period -gt $periodMax){$periodMax=$period}}
        $fx=$c -band 15
        if($fx -or $d){$key=$fx.ToString('X1'); if(!$effects.ContainsKey($key)){$effects[$key]=0}; ++$effects[$key]}
        if($fx -eq 14){$key=($d -shr 4).ToString('X1'); if(!$extended.ContainsKey($key)){$extended[$key]=0}; ++$extended[$key]}
    }
    if($badSample){$record.Warnings+="$badSample events reference invalid instrument IDs"}
    $record.Notes=$notes; $record.PeriodMin=if($notes){$periodMin}else{0}; $record.PeriodMax=$periodMax
    $record.Effects=$effects; $record.ExtendedEffects=$extended; $record.Samples=$samples
    $record.Status='layout-inspected'; $records += [pscustomobject]$record
}
$records | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath (Join-Path $outputPath 'inventory.json') -Encoding UTF8
$summary=@($records | Select-Object File,Bytes,Status,Signature,Orders,StoredPatterns,SampleBytes,LargestSample,NonemptySamples,LoopedSamples,TrailingBytes,@{Name='Effects';Expression={($_.Effects.Keys | Sort-Object)-join ','}},@{Name='Warnings';Expression={$_.Warnings -join '; '}})
$summary | Export-Csv -LiteralPath (Join-Path $outputPath 'inventory.csv') -NoTypeInformation
$summary | Format-Table File,Bytes,Orders,StoredPatterns,SampleBytes,LargestSample,Effects,TrailingBytes -AutoSize
Write-Output "Read-only layout inventory: $outputPath (not a playback/conformance test)"
