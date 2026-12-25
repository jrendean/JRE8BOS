param([string]$Port6502='COM3',[string]$PortZ80='COM4',[int]$Baud=38400,
      [ValidateSet('6502','z80')][string[]]$Machine=@('6502','z80'),[switch]$CheckStaged,
      [ValidatePattern('^[a-z0-9-]+$')][string]$LogPrefix='raycast-inventory')
# Console lifecycle smoke check only: no firmware or SD writes, no FPS claim.
$ErrorActionPreference='Stop'
$repo=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$results=@()
. (Join-Path $PSScriptRoot '../common/raycast_serial.ps1')
foreach($board in @(@('6502',$Port6502),@('z80',$PortZ80))) {
    if($board[0] -notin $Machine){continue}
    $script:port=[IO.Ports.SerialPort]::new($board[1],$Baud,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
    $port.DtrEnable=$true;$port.RtsEnable=$true;$port.WriteTimeout=500
    $transcript='';$playing=$false
    try {
        $port.Open();$port.DiscardInBuffer();Send-Console("`r")
        $reply=Read-Console 8000 -Prompt;$transcript+=$reply
        if($reply -notmatch 'A:\\>|GAMES>'){throw "No shell prompt on $($board[1])"}
        Send-Console("CD \`r");$transcript+=Read-Console 8000 -Prompt
        Send-Console("DIR GAMES`r");$reply=Read-Console 12000 -Prompt;$transcript+=$reply
        if($CheckStaged) {
            foreach($file in @('RAYCAST.COM','RAYBENCH.COM','RAYENG.OVL','RAYMENU.OVL')) {
                $length=(Get-Item (Join-Path $repo "output/$($board[0])/$file")).Length
                if($reply -notmatch ('\s'+$length+'\s+'+[regex]::Escape($file)+'(?:\s|$)')) {throw "Installed $file size differs from staged build"}
            }
        }
        foreach($module in @('RAYENG','RAYMENU')) {
            Send-Console("UTILS/HEXDUMP GAMES/$module.OVL 20`r")
            $reply=Read-Console 12000 -Prompt;$transcript+=$reply
            if($CheckStaged) {
                $expected=[IO.File]::ReadAllBytes((Join-Path $repo "output/$($board[0])/$module.OVL"))
                foreach($range in @(@(0,15),@(16,19))) {
                    $hex=($expected[$range[0]..$range[1]] | ForEach-Object {$_.ToString('X2')}) -join ' '
                    if(!$reply.Contains($hex)){throw "Installed $module header differs from staged build"}
                }
            }
        }
        Send-Console("CD GAMES`r");$transcript+=Read-Console 8000 -Prompt
        $exits=@()
        foreach($run in 0,1) {
            $playing=$true;Send-Console("RAYCAST`r")
            $reply=Read-Console 8000;$transcript+=$reply
            if($reply -notmatch 'RAYCAST:'){throw "Launch banner missing on $($board[1])"}
            if($reply -match 'GAMES>'){throw 'Game returned during launch'}
            Send-Console(' ');$reply=Read-Console 6000;$transcript+=$reply
            if($reply -match 'GAMES>'){throw 'Game returned during start'}
            Send-Console('h');$reply=Read-Console 6000;$transcript+=$reply
            if($reply -match 'GAMES>'){throw 'Game returned during help'}
            Send-Console(' ');$reply=Read-Console 6000;$transcript+=$reply
            if($reply -match 'GAMES>'){throw 'Game returned during help return'}
            # Discrete UART commands; these do not exercise held SNES input.
            foreach($key in @('a','d','w','s',' ','p','p','v','v','v','k','e','r')) {
                Send-Console($key);$reply=Read-Console 400;$transcript+=$reply
                if($reply -match 'GAMES>'){throw 'Game returned during commands'}
            }
            $clock=[Diagnostics.Stopwatch]::StartNew()
            Send-Console($(if($run){[string][char]3}else{'q'}))
            $reply=Read-Console 12000 -Prompt;$transcript+=$reply
            if($reply -notmatch 'GAMES>'){throw "Game did not return to shell on $($board[1])"}
            $playing=$false;$exits+=$clock.ElapsedMilliseconds
        }
        Send-Console("CD \`r");$transcript+=Read-Console 8000 -Prompt
        $results+=[pscustomobject]@{cpu=$board[0];port=$board[1];baud=$Baud;staged_headers_checked=[bool]$CheckStaged;exit_console_ms=$exits;scope='UART launch/help-return, command delivery, retry and q/Ctrl-C return only; no screen or held-controller observation';transcript=$transcript}
        Write-Output "PASS $($board[0]) $($board[1]): two launches and console returns"
    } finally {
        [IO.File]::WriteAllText((Join-Path $repo "output/logs/$LogPrefix-physical-$($board[0]).txt"),$transcript)
        if($port.IsOpen){if($playing){Send-Console([string][char]3);$null=Read-Console 12000 -Prompt};$port.Close()}
        $port.Dispose()
        $results | ConvertTo-Json -Depth 5 | Set-Content (Join-Path $repo "output/logs/$LogPrefix-physical-lifecycle.json")
    }
}
