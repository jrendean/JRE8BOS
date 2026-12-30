param([ValidateSet('6502','z80')][string]$Machine,[switch]$Patterns)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$tag=if($Patterns){'raypatterns'}else{'raybench2'}
$out=Join-Path $root "output/tests/$tag"
$log=Join-Path $root "output/logs/$tag-$Machine-emulator.log"
$lines=Get-Content -LiteralPath $log
if(!($lines -match '^PASS: board benchmark')){throw "Incomplete $Machine benchmark"}
$trials=foreach($line in $lines) {
    if($line -match '^BOARD cpu=(\w+) id=(\d+) mode=(bitmap|tile) phase=(render|paced) cycles=(\d+) frames=(\d+) steps=(\d+) video=(\d+) health=(\d+)$') {
        if($Matches[1] -ne $Machine){throw 'Board label mismatch'}
        [pscustomobject]@{
            CPU=$Machine;Trial=[int]$Matches[2];Mode=$Matches[3];Phase=$Matches[4]
            Cycles=[long]$Matches[5];Frames=[int]$Matches[6];Steps=[int]$Matches[7]
            Video=[int]$Matches[8];Health=[int]$Matches[9]
        }
    }
}
if($trials.Count -ne 8){throw 'Need all eight ABBA trials'}
if($Patterns) {
    if(!($lines -match '^PATTERN: ')){throw "Expected glyph benchmark on $Machine"}
    foreach($trial in $trials){if($trial.Mode -eq 'tile'){$trial.Mode='glyph'}}
}
$trials | Export-Csv "$out/$Machine-trials.csv" -NoTypeInformation
$overlay=if($Patterns){'glyph'}else{'tile'}
$summary=foreach($mode in 'bitmap',$overlay) {
    $fixed=@($trials | Where-Object {$_.Mode -eq $mode -and $_.Phase -eq 'render'})
    $turn=@($trials | Where-Object {$_.Mode -eq $mode -and $_.Phase -eq 'paced'})
    if($fixed.Count -ne 2 -or $turn.Count -ne 2){throw 'Incomplete trial pair'}
    $drawn=($turn | Measure-Object Frames -Sum).Sum
    $seconds=($turn | Measure-Object Cycles -Sum).Sum / 1e7
    [pscustomobject]@{
        CPU=$Machine;Renderer=$mode
        FixedMs=[math]::Round(($fixed | Measure-Object Cycles -Sum).Sum / 640000,2)
        TurnFrames=$drawn;TurnSeconds=[math]::Round($seconds,3)
        TurnFPS=[math]::Round($drawn/$seconds,2)
    }
}
$summary | Export-Csv "$out/$Machine-summary.csv" -NoTypeInformation
$summary | Format-Table -AutoSize
# The guest also exports two separate, full-width fixed-pose views. Keep
# the on-device cropped comparison alongside them for console verification.
Add-Type -AssemblyName System.Drawing
foreach($view in 'bitmap','tile','comparison') {
    $frame=[Drawing.Bitmap]::FromFile("$out/frame-$Machine-$view.bmp")
    try {$frame.Save("$out/frame-$Machine-$view.png",[Drawing.Imaging.ImageFormat]::Png)}
    finally {$frame.Dispose()}
}
