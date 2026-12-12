$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

# This is a colour and legibility mockup, not a game texture.  The marker
# positions are illustrative; the coast is taken from the Leyte terrain map.
$map = Join-Path $PSScriptRoot '..\ellipse-speed-comparison-test\game\Resource\data\leyte_terrain.map'
$rows = @(Get-Content $map | Where-Object { $_ -match '^\s*-?\d' } | ForEach-Object { ,@($_.Trim() -split '\s+' | ForEach-Object { [int]$_ }) })
if ($rows.Count -eq 0 -or $rows[0].Count -eq 0) { throw 'Empty height map' }
$width = $rows[0].Count
if (@($rows | Where-Object { $_.Count -ne $width }).Count) { throw 'Uneven height map' }

$terrain = New-Object System.Drawing.Bitmap $width, $rows.Count
$land = [System.Drawing.Color]::FromArgb(115, 103, 88)
$water = [System.Drawing.Color]::FromArgb(190, 190, 184)
for ($z = 0; $z -lt $rows.Count; $z++) {
    for ($x = 0; $x -lt $width; $x++) {
        $colour = if ($rows[$z][$x] -gt 0) { $land } else { $water }
        $terrain.SetPixel($x, $z, $colour)
    }
}
$image = New-Object System.Drawing.Bitmap 512, 512
$g = [System.Drawing.Graphics]::FromImage($image)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
$g.DrawImage($terrain, 0, 0, 512, 512)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$markers = @(
    @{ X=115; Y=110; Color='#90EE90' },
    @{ X=207; Y=194; Color='#87CEFA' },
    @{ X=312; Y=265; Color='#142C70' },
    @{ X=393; Y=151; Color='#791499' },
    @{ X=332; Y=385; Color='#E32222' }
)
foreach ($marker in $markers) {
    $outline = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::White)
    $fill = New-Object System.Drawing.SolidBrush ([System.Drawing.ColorTranslator]::FromHtml($marker.Color))
    $g.FillEllipse($outline, $marker.X-9, $marker.Y-9, 18, 18)
    $g.FillEllipse($fill, $marker.X-6, $marker.Y-6, 12, 12)
    $outline.Dispose(); $fill.Dispose()
}
$image.Save((Join-Path $PSScriptRoot 'terrain-colour-preview.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $image.Dispose(); $terrain.Dispose()
Write-Output "Created colour preview ($width x $($rows.Count) height samples). Markers are illustrative."
