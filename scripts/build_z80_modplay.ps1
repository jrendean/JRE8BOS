param([Parameter(Mandatory=$true)][string]$Sources,
      [Parameter(Mandatory=$true)][string]$NativeSources,
      [string]$Definitions='', [string]$ToolRoot='', [string]$OutDir='output')
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'toolchain.ps1')
$compiler=Resolve-ToolchainTool $ToolRoot 'z88dk' 'zcc'
$repo=Split-Path $PSScriptRoot -Parent
Push-Location $repo
try {
    $out=[IO.Path]::GetFullPath((Join-Path $OutDir 'z80'))
    $work=Join-Path $out 'MODPLAY.build'
    New-Item -ItemType Directory -Force $work | Out-Null
    # Reuse the common layout and its fixed BSS boundary.
    $layout=Join-Path $work 'memory.asm'
    $template=Get-Content 'src/platform/z80/app/transient_memory.asm' -Raw
    # Put initialized strings ahead of the page-aligned maps, so the alignment
    # gap can absorb their tail instead of pushing those bytes beyond the LUT.
    $template=$template.Replace('section rocode_crt_common','')
    $template=$template.Replace('section rodata_pcm_levels',"section rocode_crt_common`nsection rodata_pcm_levels")
    [IO.File]::WriteAllText($layout,$template)
    $common=@('+z80','--no-crt','-SO2','--opt-code-size','-D_Z80','-DJRE8BOS_APP',
        '-DAPP_MOD_COMPACT_CACHE','-Isrc/include','-Isrc/apps')+@($Definitions -split '\s+' | Where-Object {$_})
    $inputs=@('src/platform/z80/app/transient_start.asm','src/platform/z80/app/app_syscall.asm',
        'src/platform/z80/common/io_z80.asm')+@(($NativeSources+' '+$Sources) -split '\s+' | Where-Object {$_})
    $objects=@();$index=0
    foreach($source in $inputs) {
        $object=Join-Path $work (('{0:D2}-' -f $index)+[IO.Path]::GetFileNameWithoutExtension($source)+'.o')
        $flags=@()
        if($source.EndsWith('.c')) {
            $flags+=@('--constseg',$(if($source.EndsWith('app_pcm_mix.c')){'rodata_pcm_levels'}else{'rodata_compiler'}))
            if($source.EndsWith('modplay_state.c')) {$flags+=@('--dataseg','data_pcm_low')}
            elseif(!$source.EndsWith('app_pcm_mix.c')) {$flags+=@('--dataseg','code_crt_common')}
        }
        & $compiler @common @flags -c $source -o $object
        if($LASTEXITCODE -or !(Test-Path $object)){throw "MODPLAY compilation failed: $source"}
        $objects+=$object;$index++
    }
    function Address([string]$map,[string]$symbol) {
        $match=[regex]::Match($map,'(?m)^'+[regex]::Escape($symbol)+'\s*=\s*\$([0-9A-Fa-f]+)\b')
        if(!$match.Success){throw "Missing MODPLAY symbol: $symbol"}
        return [Convert]::ToInt32($match.Groups[1].Value,16)
    }
    # ALIGN aligns offsets within a z80asm section, not its final address.
    # Compile once, then adjust section prefixes from the actual linked map.
    $lowPad=0;$gainPad=0;$aligned=$false
    for($pass=1;$pass -le 4;$pass++) {
        $pads=@()
        foreach($entry in @(@('data_pcm_low',$lowPad),@('rodata_pcm_levels',$gainPad))) {
            $assembly=Join-Path $work ($entry[0]+'.asm');$object=[IO.Path]::ChangeExtension($assembly,'.o')
            [IO.File]::WriteAllText($assembly,"SECTION $($entry[0])`nDEFS $($entry[1]),0`n")
            & $compiler @common -c $assembly -o $object
            if($LASTEXITCODE){throw 'MODPLAY alignment assembly failed'}
            $pads+=$object
        }
        & $compiler @common $layout @pads @objects -bn (Join-Path $out 'MODPLAY.COM') -m -zorg=11520
        if($LASTEXITCODE){throw 'MODPLAY link failed'}
        $map=Get-Content (Join-Path $out 'MODPLAY.map') -Raw
        $song=Address $map '_modplay_song';$levels=Address $map '_levels'
        $gainHead=Address $map '__rodata_pcm_levels_head';$gainSize=Address $map '__rodata_pcm_levels_size'
        if($levels -lt $gainHead -or $levels -ge ($gainHead+$gainSize)){throw 'Gain maps escaped their dedicated section'}
        if(($song -band 255) -eq 0 -and ($levels -band 255) -eq 0){$aligned=$true;break}
        $lowPad=(-($song-$lowPad)) -band 255
        $gainPad=(-($levels-$gainPad)) -band 255
    }
    if(!$aligned){throw 'MODPLAY page alignment did not converge'}
    if((Address $map '_modplay_song_end') -ge 16384){throw 'MODPLAY caches overlap the bank window'}
    $bss=Address $map '__BSS_head';$tail=Address $map '__tail'
    if($bss -ne 0x7800 -or $tail -gt 32768 -or (Get-Item (Join-Path $out 'MODPLAY.COM')).Length -gt 0x4B00){throw 'MODPLAY exceeds the loader/transient window'}
    [ordered]@{passes=$pass;cache=$song;gain_maps=$levels;cache_padding=$lowPad;gain_padding=$gainPad;
        bytes=(Get-Item (Join-Path $out 'MODPLAY.COM')).Length} | ConvertTo-Json | Set-Content (Join-Path $work 'alignment.json')
    Write-Host "MODPLAY aligned in $pass link passes; cache padding $lowPad, gain padding $gainPad bytes"
} finally {Pop-Location}
