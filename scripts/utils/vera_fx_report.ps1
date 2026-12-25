function ConvertFrom-VeraFxReport([string]$Text) {
    $rows=[regex]::Matches($Text.Replace("`r",''),'(?m)^VERAFX2 (?<version>(?:[0-9A-F]{2} ){3})(?<data>(?:[0-9A-F]{2} ){29})READ (?<read>[0-9A-F]{2} [0-9A-F]{2}) RESTORED$')
    if($rows.Count -ne 1) { throw 'Missing, duplicate, malformed or unrestored VERAFX report.' }
    $expected='12 34 56 78 1E 3E 5E 7E EE 20 EE 04 A7 FA FF FF FF F4 FF FF FF FA FF FF FF A1 A2 A3 A4'
    $z80='12 34 56 78 1E 3E 5E 7E EE 20 EE 04 A7 FA FF FF FF FA FF FF FF FA FF FF FF FE FF 03 00'
    $version=$rows[0].Groups['version'].Value.Trim()
    $data=$rows[0].Groups['data'].Value.Trim()
    if($version -ne '30 9C 01') { throw "Unexpected VERA version bytes: $version" }
    $steps=$rows[0].Groups['read'].Value
    return [pscustomobject]@{version='48.156.1';data=$data;read_steps=$steps;
        matches=($data -ceq $expected -and $steps -ceq '01 01');
        z80_matches=($data -ceq $z80 -and $steps -ceq '00 00');restored=$true}
}
