param(
    [string]$OutputDirectory = "Assets/Resources/environment"
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

function New-Color {
    param(
        [int]$Red,
        [int]$Green,
        [int]$Blue
    )

    return [System.Drawing.Color]::FromArgb(255, $Red, $Green, $Blue)
}

function New-PointF {
    param(
        [double]$X,
        [double]$Y
    )

    return [System.Drawing.PointF]::new(
        [single]$X,
        [single]$Y)
}

function Add-FilledPolygon {
    param(
        [System.Drawing.Graphics]$Graphics,
        [System.Drawing.Color]$Color,
        [System.Drawing.PointF[]]$Points
    )

    $brush = [System.Drawing.SolidBrush]::new($Color)
    try {
        $Graphics.FillPolygon($brush, $Points)
    }
    finally {
        $brush.Dispose()
    }
}

function Add-LineStrip {
    param(
        [System.Drawing.Graphics]$Graphics,
        [System.Drawing.Color]$Color,
        [single]$Width,
        [System.Drawing.PointF[]]$Points
    )

    $pen = [System.Drawing.Pen]::new($Color, $Width)
    $pen.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pen.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $pen.LineJoin = [System.Drawing.Drawing2D.LineJoin]::Round
    try {
        $Graphics.DrawLines($pen, $Points)
    }
    finally {
        $pen.Dispose()
    }
}

function New-GroundTexture {
    param([string]$Path)

    $size = 1024
    $bitmap = [System.Drawing.Bitmap]::new($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.Clear((New-Color 56 45 60))

    try {
        $random = [System.Random]::new(7241)
        $cellSize = 128

        for ($y = 0; $y -lt $size; $y += $cellSize) {
            for ($x = 0; $x -lt $size; $x += $cellSize) {
                $centerX = $x + $cellSize / 2 + $random.Next(-18, 19)
                $centerY = $y + $cellSize / 2 + $random.Next(-18, 19)
                $shade = $random.Next(-5, 7)
                $colorOne = New-Color `
                    (64 + $shade) `
                    (51 + $shade) `
                    (68 + $shade)
                $colorTwo = New-Color `
                    (72 + $shade) `
                    (57 + $shade) `
                    (76 + $shade)

                Add-FilledPolygon $graphics $colorOne @(
                    (New-PointF $x $y),
                    (New-PointF ($x + $cellSize) $y),
                    (New-PointF $centerX $centerY))
                Add-FilledPolygon $graphics $colorTwo @(
                    (New-PointF ($x + $cellSize) $y),
                    (New-PointF ($x + $cellSize) ($y + $cellSize)),
                    (New-PointF $centerX $centerY))
                Add-FilledPolygon $graphics $colorOne @(
                    (New-PointF ($x + $cellSize) ($y + $cellSize)),
                    (New-PointF $x ($y + $cellSize)),
                    (New-PointF $centerX $centerY))
                Add-FilledPolygon $graphics $colorTwo @(
                    (New-PointF $x ($y + $cellSize)),
                    (New-PointF $x $y),
                    (New-PointF $centerX $centerY))
            }
        }

        $facetPen = [System.Drawing.Pen]::new(
            (New-Color 92 75 96),
            2.0)
        try {
            for ($coordinate = 0; $coordinate -le $size; $coordinate += $cellSize) {
                $graphics.DrawLine($facetPen, 0, $coordinate, $size, $coordinate)
                $graphics.DrawLine($facetPen, $coordinate, 0, $coordinate, $size)
            }
        }
        finally {
            $facetPen.Dispose()
        }

        Add-LineStrip $graphics (New-Color 12 99 111) 13 @(
            (New-PointF 0 710),
            (New-PointF 120 675),
            (New-PointF 205 715),
            (New-PointF 310 665),
            (New-PointF 402 690))
        Add-LineStrip $graphics (New-Color 24 193 210) 5 @(
            (New-PointF 0 710),
            (New-PointF 120 675),
            (New-PointF 205 715),
            (New-PointF 310 665),
            (New-PointF 402 690))
        Add-LineStrip $graphics (New-Color 24 193 210) 4 @(
            (New-PointF 205 715),
            (New-PointF 174 795),
            (New-PointF 92 838))
        Add-LineStrip $graphics (New-Color 24 193 210) 3 @(
            (New-PointF 310 665),
            (New-PointF 352 590),
            (New-PointF 416 552))

        Add-LineStrip $graphics (New-Color 123 43 7) 16 @(
            (New-PointF 1024 332),
            (New-PointF 900 370),
            (New-PointF 826 330),
            (New-PointF 744 390),
            (New-PointF 654 360))
        Add-LineStrip $graphics (New-Color 234 75 4) 6 @(
            (New-PointF 1024 332),
            (New-PointF 900 370),
            (New-PointF 826 330),
            (New-PointF 744 390),
            (New-PointF 654 360))
        Add-LineStrip $graphics (New-Color 234 75 4) 5 @(
            (New-PointF 826 330),
            (New-PointF 792 235),
            (New-PointF 720 194))
        Add-LineStrip $graphics (New-Color 234 75 4) 4 @(
            (New-PointF 744 390),
            (New-PointF 780 475),
            (New-PointF 858 510))

        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

function New-BackgroundTexture {
    param([string]$Path)

    $width = 1536
    $height = 768
    $bitmap = [System.Drawing.Bitmap]::new($width, $height)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.Clear((New-Color 45 25 40))

    try {
        Add-FilledPolygon $graphics (New-Color 72 35 50) @(
            (New-PointF 0 0),
            (New-PointF 1536 0),
            (New-PointF 1536 380),
            (New-PointF 0 380))
        Add-FilledPolygon $graphics (New-Color 138 48 31) @(
            (New-PointF 0 300),
            (New-PointF 1536 300),
            (New-PointF 1536 560),
            (New-PointF 0 560))
        Add-FilledPolygon $graphics (New-Color 232 69 12) @(
            (New-PointF 0 390),
            (New-PointF 1536 390),
            (New-PointF 1536 570),
            (New-PointF 0 570))

        Add-FilledPolygon $graphics (New-Color 67 40 53) @(
            (New-PointF 0 415),
            (New-PointF 150 330),
            (New-PointF 270 405),
            (New-PointF 410 300),
            (New-PointF 560 412),
            (New-PointF 720 345),
            (New-PointF 900 420),
            (New-PointF 1070 325),
            (New-PointF 1240 405),
            (New-PointF 1390 315),
            (New-PointF 1536 410),
            (New-PointF 1536 650),
            (New-PointF 0 650))
        Add-FilledPolygon $graphics (New-Color 48 31 43) @(
            (New-PointF 0 505),
            (New-PointF 220 410),
            (New-PointF 360 500),
            (New-PointF 560 390),
            (New-PointF 720 520),
            (New-PointF 920 430),
            (New-PointF 1090 510),
            (New-PointF 1280 405),
            (New-PointF 1536 515),
            (New-PointF 1536 768),
            (New-PointF 0 768))

        Add-FilledPolygon $graphics (New-Color 51 29 41) @(
            (New-PointF 785 472),
            (New-PointF 995 112),
            (New-PointF 1190 470))
        Add-FilledPolygon $graphics (New-Color 65 35 48) @(
            (New-PointF 995 112),
            (New-PointF 1190 470),
            (New-PointF 1075 416))
        Add-FilledPolygon $graphics (New-Color 92 43 48) @(
            (New-PointF 785 472),
            (New-PointF 995 112),
            (New-PointF 928 445))

        Add-LineStrip $graphics (New-Color 103 38 8) 34 @(
            (New-PointF 997 126),
            (New-PointF 1014 228),
            (New-PointF 982 325),
            (New-PointF 1015 466),
            (New-PointF 1000 612))
        Add-LineStrip $graphics (New-Color 249 83 6) 17 @(
            (New-PointF 997 126),
            (New-PointF 1014 228),
            (New-PointF 982 325),
            (New-PointF 1015 466),
            (New-PointF 1000 612))

        foreach ($lavaX in @(120, 430, 1325)) {
            Add-LineStrip $graphics (New-Color 238 76 5) 18 @(
                (New-PointF $lavaX 500),
                (New-PointF ($lavaX + 4) 620),
                (New-PointF ($lavaX - 3) 768))
        }

        $hornColor = New-Color 185 155 119
        foreach ($horn in @(
            @((New-PointF 120 650), (New-PointF 205 535), (New-PointF 178 672)),
            @((New-PointF 355 690), (New-PointF 440 570), (New-PointF 420 700)),
            @((New-PointF 1190 690), (New-PointF 1260 565), (New-PointF 1246 700)),
            @((New-PointF 1390 680), (New-PointF 1470 545), (New-PointF 1450 700)))) {
            Add-FilledPolygon $graphics $hornColor $horn
        }

        $ashColor = New-Color 235 79 16
        foreach ($ash in @(
            @((New-PointF 120 175), (New-PointF 132 166), (New-PointF 140 180), (New-PointF 127 187)),
            @((New-PointF 350 245), (New-PointF 365 235), (New-PointF 372 248), (New-PointF 357 255)),
            @((New-PointF 690 150), (New-PointF 704 143), (New-PointF 711 157), (New-PointF 698 163)),
            @((New-PointF 1280 205), (New-PointF 1295 196), (New-PointF 1302 210), (New-PointF 1288 216)))) {
            Add-FilledPolygon $graphics $ashColor $ash
        }

        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

function Write-GroundObj {
    param([string]$Path)

    $lines = [System.Collections.Generic.List[string]]::new()
    $lines.Add("# Low-poly volcanic arena ground")
    $lines.Add("# Local bounds: X/Y -1..1, Z 0; compatible with the existing plane transform")
    $lines.Add("mtllib volcanic_arena_ground.mtl")
    $lines.Add("o VolcanicArenaGround")

    $gridSize = 8
    for ($y = 0; $y -le $gridSize; $y++) {
        for ($x = 0; $x -le $gridSize; $x++) {
            $positionX = -1.0 + 2.0 * $x / $gridSize
            $positionY = -1.0 + 2.0 * $y / $gridSize
            $lines.Add(("v {0:F6} {1:F6} 0.000000" -f $positionX, $positionY))
        }
    }

    for ($y = 0; $y -le $gridSize; $y++) {
        for ($x = 0; $x -le $gridSize; $x++) {
            $u = $x / [double]$gridSize
            $v = 1.0 - $y / [double]$gridSize
            $lines.Add(("vt {0:F6} {1:F6}" -f $u, $v))
        }
    }

    $lines.Add("vn 0.000000 0.000000 1.000000")
    $lines.Add("usemtl ArenaRock")
    $lines.Add("s off")

    for ($y = 0; $y -lt $gridSize; $y++) {
        for ($x = 0; $x -lt $gridSize; $x++) {
            $topLeft = $y * ($gridSize + 1) + $x + 1
            $topRight = $topLeft + 1
            $bottomLeft = $topLeft + $gridSize + 1
            $bottomRight = $bottomLeft + 1

            if ((($x + $y) % 2) -eq 0) {
                $lines.Add("f $topLeft/$topLeft/1 $topRight/$topRight/1 $bottomRight/$bottomRight/1")
                $lines.Add("f $topLeft/$topLeft/1 $bottomRight/$bottomRight/1 $bottomLeft/$bottomLeft/1")
            }
            else {
                $lines.Add("f $topLeft/$topLeft/1 $topRight/$topRight/1 $bottomLeft/$bottomLeft/1")
                $lines.Add("f $topRight/$topRight/1 $bottomRight/$bottomRight/1 $bottomLeft/$bottomLeft/1")
            }
        }
    }

    [System.IO.File]::WriteAllLines($Path, $lines)
}

function Write-BackgroundObj {
    param([string]$Path)

    $content = @"
# Three-panel volcanic caldera backdrop
# Designed to sit behind the arena on the +Z side
mtllib volcanic_caldera_background.mtl
o VolcanicCalderaBackground
v -36.000000 -3.000000 24.000000
v -36.000000 22.000000 24.000000
v -12.000000 -3.000000 30.000000
v -12.000000 22.000000 30.000000
v 12.000000 -3.000000 30.000000
v 12.000000 22.000000 30.000000
v 36.000000 -3.000000 24.000000
v 36.000000 22.000000 24.000000
vt 0.000000 1.000000
vt 0.000000 0.000000
vt 0.333333 1.000000
vt 0.333333 0.000000
vt 0.666667 1.000000
vt 0.666667 0.000000
vt 1.000000 1.000000
vt 1.000000 0.000000
vn 0.242536 0.000000 -0.970143
vn 0.000000 0.000000 -1.000000
vn -0.242536 0.000000 -0.970143
usemtl CalderaBackdrop
s off
f 1/1/1 2/2/1 4/4/1
f 1/1/1 4/4/1 3/3/1
f 3/3/2 4/4/2 6/6/2
f 3/3/2 6/6/2 5/5/2
f 5/5/3 6/6/3 8/8/3
f 5/5/3 8/8/3 7/7/3
"@

    [System.IO.File]::WriteAllText($Path, $content.TrimStart())
}

[System.IO.Directory]::CreateDirectory($OutputDirectory) | Out-Null

$groundTexturePath = Join-Path $OutputDirectory "volcanic_arena_ground.png"
$backgroundTexturePath = Join-Path $OutputDirectory "volcanic_caldera_background.png"

New-GroundTexture $groundTexturePath
New-BackgroundTexture $backgroundTexturePath
Write-GroundObj (Join-Path $OutputDirectory "volcanic_arena_ground.obj")
Write-BackgroundObj (Join-Path $OutputDirectory "volcanic_caldera_background.obj")

$groundMaterial = @"
# Volcanic arena ground material
newmtl ArenaRock
Ns 16.000000
Ka 1.000000 1.000000 1.000000
Kd 1.000000 1.000000 1.000000
Ks 0.080000 0.080000 0.080000
d 1.000000
illum 2
map_Kd volcanic_arena_ground.png
"@
[System.IO.File]::WriteAllText(
    (Join-Path $OutputDirectory "volcanic_arena_ground.mtl"),
    $groundMaterial.TrimStart())

$backgroundMaterial = @"
# Volcanic caldera background material
newmtl CalderaBackdrop
Ns 8.000000
Ka 1.000000 1.000000 1.000000
Kd 1.000000 1.000000 1.000000
Ks 0.020000 0.020000 0.020000
d 1.000000
illum 2
map_Kd volcanic_caldera_background.png
"@
[System.IO.File]::WriteAllText(
    (Join-Path $OutputDirectory "volcanic_caldera_background.mtl"),
    $backgroundMaterial.TrimStart())

Write-Output "Generated volcanic arena resources in $OutputDirectory"
