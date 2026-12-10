# Shared paced shell transport. Caller owns/configures/disposes $script:port.
function Send-Console([string]$Text) {
    foreach($ch in $Text.ToCharArray()){$script:port.Write([string]$ch);Start-Sleep -Milliseconds 12}
}
function Read-Console([int]$Milliseconds,[switch]$Prompt) {
    $timer=[Diagnostics.Stopwatch]::StartNew();$text=''
    do {
        Start-Sleep -Milliseconds 50
        $text+=$script:port.ReadExisting()
        if($Prompt -and $text -match '(?m)(A:\\>|GAMES>)\s*$'){break}
    } while($timer.ElapsedMilliseconds -lt $Milliseconds)
    return $text
}
