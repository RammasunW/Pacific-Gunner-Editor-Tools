param([ValidateSet('ship','planes')][string]$Mode = '', [switch]$NoLaunch)
$ErrorActionPreference = 'Stop'
if (-not $Mode) {
 Write-Host '1. Enemy ship and aircraft: bombers should choose surface targets.'
 Write-Host '2. Enemy aircraft only: bombers should not drop at them.'
 do { $choice=Read-Host 'Choose 1 or 2' } until ($choice -in @('1','2'))
 $Mode=if($choice -eq '1'){'ship'}else{'planes'}
}
$template=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'scenario-template.dat')
$names=@('air_a20','air_b17','air_b25','air_b29','air_tbf','air_a6','air_g4','air_g8','air_ki21','air_ki43','air_ki45','air_ki84','air_g4_torpedo')
$events=[System.Collections.Generic.List[string]]::new()
foreach($name in $names) {
 $found=@($template | Where-Object { $_ -match ('^event_add_entity3:\s+\S+\s+\S+\s+'+[regex]::Escape($name)+'\s+') })
 if($found.Count -ne 1){throw "Missing or duplicate aircraft spawn: $name"}
 $events.Add($found[0])
}
if($Mode -eq 'ship') {
 $ship=@($template | Where-Object { $_ -match '^event_add_entity:\s+\S+\s+enemy\s+fleet_yamato\s+' })
 if($ship.Count -ne 1){throw 'Missing Yamato spawn'}
 $events.Add($ship[0])
}
$out=[System.Collections.Generic.List[string]]::new()
foreach($line in $template) {
 if($line -match '^event_add_entity(?:3|_gun)?:' -and $line -notmatch '^event_add_entity_gun:\s+\S+\s+friend\s+ellipse_observer\s' -and $line -notmatch '^event_add_entity:\s+\S+\s+friend\s+(?:sky_\w+|water|player_ship)\s') {continue}
 if($line -match '^event_text:.*PHSAD AIRCRAFT TEST') {
  foreach($event in ($events | Sort-Object { [double](($_ -split '\s+')[1]) })){$out.Add($event)}
  $title=if($Mode -eq 'ship'){'TARGET TEST: SHIP AND AIRCRAFT'}else{'TARGET TEST: AIRCRAFT ONLY'}
  $out.Add(('event_text: 0.0 "{0}" 15.0' -f $title))
 } else {$out.Add($line)}
}
$target=Join-Path $PSScriptRoot 'game\Resource\data\area_leyte_terrain_test.dat'
[IO.File]::WriteAllLines($target,$out,[Text.Encoding]::ASCII)
Write-Host "Prepared test: $Mode"
if(-not $NoLaunch){$game=Join-Path $PSScriptRoot 'game';Start-Process -FilePath (Join-Path $game 'Record air combat.exe') -WorkingDirectory $game}
