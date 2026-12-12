$ErrorActionPreference='Stop'
$path=Join-Path $PSScriptRoot 'game\Resource\data\enemy.dat'
$data=[IO.File]::ReadAllText($path)
foreach($setting in @(@('air_p38','80.0'),@('air_tbf','120.0'),@('air_b17','180.0'),@('air_b29','240.0'))) {
    $pattern='(?s)(struct enemy\s*=\s*\{\s*string\s+name\s*=\s*"'+[regex]::Escape($setting[0])+'";(?:(?!\};).)*?float\s+life\s*=\s*)16\.0'
    $matches=[regex]::Matches($data,$pattern)
    if($matches.Count -ne 1){throw "Expected one unchanged health value for $($setting[0]); found $($matches.Count)"}
    $value=$setting[1]
    $data=[regex]::Replace($data,$pattern,([System.Text.RegularExpressions.MatchEvaluator]{param($m) $m.Groups[1].Value+$value}))
}
[IO.File]::WriteAllText($path,$data,[Text.Encoding]::ASCII)
