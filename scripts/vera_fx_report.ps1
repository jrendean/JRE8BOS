function ConvertFrom-VeraFxReport([string]$Text) {
    $rows=[regex]::Matches($Text.Replace("`r",''),'(?m)^VERAFX1 (?<version>(?:[0-9A-F]{2} ){3})(?<data>(?:[0-9A-F]{2} ){29})RESTORED$')
    if($rows.Count -ne 1) { throw 'Missing, duplicate, malformed or unrestored VERAFX report.' }
    $expected='12 34 56 78 1E 3E 5E 7E EE 20 EE 04 A7 FA FF FF FF F4 FF FF FF FA FF FF FF A1 A2 A3 A4'
    $version=$rows[0].Groups['version'].Value.Trim()
    $data=$rows[0].Groups['data'].Value.Trim()
    if($version -ne '30 9C 01') { throw "Unexpected VERA version bytes: $version" }
    return [pscustomobject]@{version='48.156.1';data=$data;matches=($data -ceq $expected);restored=$true}
}
