param([ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),
      [string]$Port6502='COM3',[string]$PortZ80='COM4',[int]$Baud=38400,[switch]$Tiles)
$program=if($Tiles){"RAYBNCH2"}else{"RAYBENCH"}
$tag=if($Tiles){"raybench2"}else{"raycast-board"}
# Physical wall time from UART markers, not emulated cycles or assumed CPU Hz.
# BEGIN/END receipt includes marker transmission and host scheduling uncertainty.
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
. (Join-Path $PSScriptRoot '../common/raycast_serial.ps1')
$rows=@()
foreach($cpu in $Machine) {
    $name=if($cpu -eq '6502'){$Port6502}else{$PortZ80}
    $script:port=[IO.Ports.SerialPort]::new($name,$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $port.DtrEnable=$true;$port.RtsEnable=$true;$port.WriteTimeout=500
    $text='';$running=$false;$begins=@{};$ends=@{};$count=0;$healthFirst=-1
    try {
        $port.Open();$port.DiscardInBuffer();Send-Console("`r")
        $reply=Read-Console 8000 -Prompt;$text+=$reply
        if($reply -notmatch 'A:\\>|GAMES>'){throw "No prompt on $name"}
        Send-Console("CD \`r");$text+=Read-Console 8000 -Prompt
        Send-Console("DIR GAMES`r");$reply=Read-Console 12000 -Prompt;$text+=$reply
        $required=@("$program.COM","RAYENG.OVL")
        if(!$Tiles){$required+=@("RAYCAST.COM","RAYMENU.OVL")}
        foreach($file in $required) {
            $size=(Get-Item (Join-Path $repo "output/$cpu/$file")).Length
            $pattern='\s'+$size+'\s+'+[regex]::Escape($file)+'(?:\s|$)'
            if($reply -notmatch $pattern){throw "Update $cpu staged GAMES folder first ($file size $size)"}
        }
        $running=$true;Send-Console("GAMES/$program`r");$clock=[Diagnostics.Stopwatch]::StartNew();$buffer=''
        while($clock.ElapsedMilliseconds -lt 150000) {
            $chunk=$port.ReadExisting();$text+=$chunk;$buffer+=$chunk
            $stamp=$clock.Elapsed.TotalMilliseconds
            while(($newline=$buffer.IndexOf("`n")) -ge 0) {
                $line=$buffer.Substring(0,$newline).Trim();$buffer=$buffer.Substring($newline+1)
                if($line -match '^RB (BEGIN|END) ([0-9A-F]{4})$') {
                    $id=[Convert]::ToInt32($Matches[2],16)
                    if($Matches[1] -eq 'BEGIN'){$begins[$id]=$stamp}else{$ends[$id]=$stamp}
                }
                if($line -match '^RB DATA ([0-9A-F]{4}) frames=([0-9A-F]{4}) steps=([0-9A-F]{4}) video=([0-9A-F]{4}) dropped=([0-9A-F]{4}) angle=([0-9A-F]{4}) health=([0-9A-F]{4})$') {
                    $id=[Convert]::ToInt32($Matches[1],16);$frames=[Convert]::ToInt32($Matches[2],16);$steps=[Convert]::ToInt32($Matches[3],16)
                    $video=[Convert]::ToInt32($Matches[4],16);$drops=[Convert]::ToInt32($Matches[5],16);$angle=[Convert]::ToInt32($Matches[6],16);$health=[Convert]::ToInt32($Matches[7],16)
                    if($id -ne $count -or $id -gt 7 -or !$begins.ContainsKey($id) -or !$ends.ContainsKey($id)){throw 'Incomplete/out-of-order benchmark markers'}
                    if($steps -ne 32 -or $frames -lt 1 -or $frames -gt 32 -or $drops){throw 'Unexpected benchmark work or dropped commands'}
                    if($id -lt 4 -and ($frames -ne 32 -or $angle -ne 96 -or $health -ne 100)){throw 'Fixed-pose result differs'}
                    if($id -ge 4){if($id -eq 4){$healthFirst=$health};if($angle -ne 0 -or $video -lt 192 -or $health -ne $healthFirst){throw 'Held-turn result differs'}}
                    $ms=$ends[$id]-$begins[$id]
                    if($ms -le 0){throw 'Invalid UART timing interval'}
                    $rows+=[pscustomobject]@{cpu=$cpu;port=$name;trial=$id;mode=$(if(($id%4) -in 1,2){if($Tiles){'tile'}else{'40R'}}else{if($Tiles){'bitmap'}else{'40'}});phase=$(if($id -lt 4){'render'}else{'paced'});wall_ms=[Math]::Round($ms,2);frames=$frames;steps=$steps;video=$video;dropped=$drops;angle=$angle;health=$health;ms_per_completed_frame=[Math]::Round($ms/$frames,2);run_complete=$false;source='UART line receipt; 5 ms polling plus host scheduling/marker overhead'}
                    ++$count;Write-Output "$cpu trial $id ($($rows[-1].mode)) : $([Math]::Round($ms,1)) ms, $frames frames"
                }
            }
            if($text -match 'RAYBENCH: complete' -and $buffer -match 'A:\\>\s*$'){break}
            if($text -match 'RAYBENCH: cancelled'){throw 'Board benchmark cancelled/failed'}
            Start-Sleep -Milliseconds 5
        }
        if($count -ne 8 -or $text -notmatch 'RAYBENCH: complete' -or $buffer -notmatch 'A:\\>\s*$'){throw "Incomplete $cpu benchmark/console return"}
        $running=$false;foreach($row in $rows){if($row.cpu -eq $cpu){$row.run_complete=$true}}
        Write-Output "PASS $cpu benchmark and root prompt"
    } finally {
        if($port.IsOpen){if($running){$port.Write([string][char]3);$text+=Read-Console 12000 -Prompt};$port.Close()}
        $port.Dispose()
        [IO.File]::WriteAllText((Join-Path $repo "output/logs/$tag-$cpu-physical.txt"),$text)
        $rows | Export-Csv (Join-Path $repo "output/logs/$tag-physical.csv") -NoTypeInformation
    }
}
