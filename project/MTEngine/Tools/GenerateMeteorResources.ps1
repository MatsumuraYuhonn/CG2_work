param(
    [string]$OutputDirectory = "Assets/Resources/meteor"
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

function New-Point3 {
    param(
        [double]$X,
        [double]$Y,
        [double]$Z
    )

    return [PSCustomObject]@{
        X = $X
        Y = $Y
        Z = $Z
    }
}

function Get-NormalizedPoint {
    param([object]$Point)

    $length = [Math]::Sqrt(
        $Point.X * $Point.X +
        $Point.Y * $Point.Y +
        $Point.Z * $Point.Z)

    return New-Point3 `
        ($Point.X / $length) `
        ($Point.Y / $length) `
        ($Point.Z / $length)
}

function Get-FaceNormal {
    param(
        [object]$A,
        [object]$B,
        [object]$C
    )

    $edgeOneX = $B.X - $A.X
    $edgeOneY = $B.Y - $A.Y
    $edgeOneZ = $B.Z - $A.Z
    $edgeTwoX = $C.X - $A.X
    $edgeTwoY = $C.Y - $A.Y
    $edgeTwoZ = $C.Z - $A.Z

    return Get-NormalizedPoint (New-Point3 `
        ($edgeOneY * $edgeTwoZ - $edgeOneZ * $edgeTwoY) `
        ($edgeOneZ * $edgeTwoX - $edgeOneX * $edgeTwoZ) `
        ($edgeOneX * $edgeTwoY - $edgeOneY * $edgeTwoX))
}

function Get-PointBetween {
    param(
        [object]$From,
        [object]$To,
        [double]$Rate,
        [object]$Normal,
        [double]$NormalOffset
    )

    return New-Point3 `
        ($From.X + ($To.X - $From.X) * $Rate +
            $Normal.X * $NormalOffset) `
        ($From.Y + ($To.Y - $From.Y) * $Rate +
            $Normal.Y * $NormalOffset) `
        ($From.Z + ($To.Z - $From.Z) * $Rate +
            $Normal.Z * $NormalOffset)
}

function New-MeteorTexture {
    param([string]$Path)

    $size = 512
    $bitmap = [System.Drawing.Bitmap]::new($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)

    try {
        $colors = @(
            [System.Drawing.Color]::FromArgb(255, 43, 28, 42),
            [System.Drawing.Color]::FromArgb(255, 61, 39, 56),
            [System.Drawing.Color]::FromArgb(255, 255, 91, 5),
            [System.Drawing.Color]::FromArgb(255, 255, 147, 22)
        )
        $halfSize = $size / 2

        for ($index = 0; $index -lt $colors.Count; $index++) {
            $x = ($index % 2) * $halfSize
            $y = [Math]::Floor($index / 2) * $halfSize
            $brush = [System.Drawing.SolidBrush]::new($colors[$index])
            try {
                $graphics.FillRectangle(
                    $brush,
                    $x,
                    $y,
                    $halfSize,
                    $halfSize)
            }
            finally {
                $brush.Dispose()
            }
        }

        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

function New-DamageIndicatorTexture {
    param([string]$Path)

    $size = 512
    $margin = 24
    $bitmap = [System.Drawing.Bitmap]::new($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.Clear([System.Drawing.Color]::Transparent)

    try {
        $fillBrush = [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb(72, 255, 34, 42))
        $ringPen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb(245, 255, 42, 32),
            18.0)
        $markerBrush = [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb(255, 255, 57, 38))

        try {
            $diameter = $size - $margin * 2
            $graphics.FillEllipse(
                $fillBrush,
                $margin,
                $margin,
                $diameter,
                $diameter)
            $graphics.DrawEllipse(
                $ringPen,
                $margin,
                $margin,
                $diameter,
                $diameter)

            $center = $size / 2
            $outer = $margin + 10
            $inner = $margin + 58
            $halfWidth = 19

            $graphics.FillPolygon($markerBrush, @(
                [System.Drawing.PointF]::new($center, $inner),
                [System.Drawing.PointF]::new($center - $halfWidth, $outer),
                [System.Drawing.PointF]::new($center + $halfWidth, $outer)))
            $graphics.FillPolygon($markerBrush, @(
                [System.Drawing.PointF]::new($center, $size - $inner),
                [System.Drawing.PointF]::new($center - $halfWidth, $size - $outer),
                [System.Drawing.PointF]::new($center + $halfWidth, $size - $outer)))
            $graphics.FillPolygon($markerBrush, @(
                [System.Drawing.PointF]::new($inner, $center),
                [System.Drawing.PointF]::new($outer, $center - $halfWidth),
                [System.Drawing.PointF]::new($outer, $center + $halfWidth)))
            $graphics.FillPolygon($markerBrush, @(
                [System.Drawing.PointF]::new($size - $inner, $center),
                [System.Drawing.PointF]::new($size - $outer, $center - $halfWidth),
                [System.Drawing.PointF]::new($size - $outer, $center + $halfWidth)))
        }
        finally {
            $fillBrush.Dispose()
            $ringPen.Dispose()
            $markerBrush.Dispose()
        }

        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

function New-CountdownRingTexture {
    param([string]$Path)

    $size = 512
    $margin = 26
    $bitmap = [System.Drawing.Bitmap]::new($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.Clear([System.Drawing.Color]::Transparent)

    try {
        $outerPen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb(255, 255, 210, 54),
            22.0)
        $highlightPen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb(255, 255, 250, 192),
            7.0)
        try {
            $diameter = $size - $margin * 2
            $graphics.DrawEllipse(
                $outerPen,
                $margin,
                $margin,
                $diameter,
                $diameter)
            $graphics.DrawEllipse(
                $highlightPen,
                $margin,
                $margin,
                $diameter,
                $diameter)
        }
        finally {
            $outerPen.Dispose()
            $highlightPen.Dispose()
        }

        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

function New-ImpactFlashTexture {
    param([string]$Path)

    $size = 512
    $margin = 20
    $bitmap = [System.Drawing.Bitmap]::new($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.Clear([System.Drawing.Color]::Transparent)

    try {
        $fillBrush = [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb(150, 255, 229, 92))
        $ringPen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb(255, 255, 255, 220),
            24.0)
        try {
            $diameter = $size - $margin * 2
            $graphics.FillEllipse(
                $fillBrush,
                $margin,
                $margin,
                $diameter,
                $diameter)
            $graphics.DrawEllipse(
                $ringPen,
                $margin,
                $margin,
                $diameter,
                $diameter)
        }
        finally {
            $fillBrush.Dispose()
            $ringPen.Dispose()
        }

        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }
}

function Write-MeteorObj {
    param([string]$Path)

    $phi = (1.0 + [Math]::Sqrt(5.0)) / 2.0
    $vertices = @(
        (New-Point3 -1.0 $phi 0.0),
        (New-Point3 1.0 $phi 0.0),
        (New-Point3 -1.0 (-$phi) 0.0),
        (New-Point3 1.0 (-$phi) 0.0),
        (New-Point3 0.0 -1.0 $phi),
        (New-Point3 0.0 1.0 $phi),
        (New-Point3 0.0 -1.0 (-$phi)),
        (New-Point3 0.0 1.0 (-$phi)),
        (New-Point3 $phi 0.0 -1.0),
        (New-Point3 $phi 0.0 1.0),
        (New-Point3 (-$phi) 0.0 -1.0),
        (New-Point3 (-$phi) 0.0 1.0)
    )
    $radiusRates = @(1.06, 0.96, 1.02, 1.09, 0.94, 1.04,
        1.08, 0.97, 1.03, 0.95, 1.07, 0.98)

    for ($index = 0; $index -lt $vertices.Count; $index++) {
        $normalized = Get-NormalizedPoint $vertices[$index]
        $vertices[$index] = New-Point3 `
            ($normalized.X * $radiusRates[$index]) `
            ($normalized.Y * $radiusRates[$index]) `
            ($normalized.Z * $radiusRates[$index])
    }

    $faces = @(
        @(0, 11, 5), @(0, 5, 1), @(0, 1, 7), @(0, 7, 10), @(0, 10, 11),
        @(1, 5, 9), @(5, 11, 4), @(11, 10, 2), @(10, 7, 6), @(7, 1, 8),
        @(3, 9, 4), @(3, 4, 2), @(3, 2, 6), @(3, 6, 8), @(3, 8, 9),
        @(4, 9, 5), @(2, 4, 11), @(6, 2, 10), @(8, 6, 7), @(9, 8, 1)
    )
    $crackFaceIndices = @(0, 3, 5, 7, 10, 13, 16, 18)
    $lines = [System.Collections.Generic.List[string]]::new()

    $lines.Add("# Lightweight faceted volcanic meteor")
    $lines.Add("mtllib volcanic_meteor.mtl")
    $lines.Add("o VolcanicMeteor")

    foreach ($vertex in $vertices) {
        $lines.Add((
            "v {0:F6} {1:F6} {2:F6}" -f
            $vertex.X,
            $vertex.Y,
            $vertex.Z))
    }

    $crackVertices = [System.Collections.Generic.List[object]]::new()
    foreach ($faceIndex in $crackFaceIndices) {
        $face = $faces[$faceIndex]
        $a = $vertices[$face[0]]
        $b = $vertices[$face[1]]
        $c = $vertices[$face[2]]
        $normal = Get-FaceNormal $a $b $c
        $center = New-Point3 `
            (($a.X + $b.X + $c.X) / 3.0) `
            (($a.Y + $b.Y + $c.Y) / 3.0) `
            (($a.Z + $b.Z + $c.Z) / 3.0)

        $crackVertices.Add((
            Get-PointBetween $center $a 0.72 $normal 0.012))
        $crackVertices.Add((
            Get-PointBetween $center $b 0.58 $normal 0.012))
        $crackVertices.Add((
            Get-PointBetween $center $c 0.10 $normal 0.012))
    }

    foreach ($vertex in $crackVertices) {
        $lines.Add((
            "v {0:F6} {1:F6} {2:F6}" -f
            $vertex.X,
            $vertex.Y,
            $vertex.Z))
    }

    # OBJ V is flipped by the engine. These coordinates sample the intended
    # top dark quadrants and bottom orange quadrants after loading.
    $lines.Add("vt 0.250000 0.750000")
    $lines.Add("vt 0.750000 0.750000")
    $lines.Add("vt 0.250000 0.250000")
    $lines.Add("vt 0.750000 0.250000")

    foreach ($face in $faces) {
        $normal = Get-FaceNormal `
            $vertices[$face[0]] `
            $vertices[$face[1]] `
            $vertices[$face[2]]
        $lines.Add((
            "vn {0:F6} {1:F6} {2:F6}" -f
            $normal.X,
            $normal.Y,
            $normal.Z))
    }

    foreach ($faceIndex in $crackFaceIndices) {
        $face = $faces[$faceIndex]
        $normal = Get-FaceNormal `
            $vertices[$face[0]] `
            $vertices[$face[1]] `
            $vertices[$face[2]]
        $lines.Add((
            "vn {0:F6} {1:F6} {2:F6}" -f
            $normal.X,
            $normal.Y,
            $normal.Z))
    }

    $lines.Add("usemtl Meteor")
    $lines.Add("s off")

    for ($faceIndex = 0; $faceIndex -lt $faces.Count; $faceIndex++) {
        $face = $faces[$faceIndex]
        $textureIndex = ($faceIndex % 2) + 1
        $normalIndex = $faceIndex + 1
        $vertexOne = $face[0] + 1
        $vertexTwo = $face[1] + 1
        $vertexThree = $face[2] + 1
        $lines.Add(
            "f $vertexOne/$textureIndex/$normalIndex " +
            "$vertexTwo/$textureIndex/$normalIndex " +
            "$vertexThree/$textureIndex/$normalIndex")
    }

    for ($crackIndex = 0;
         $crackIndex -lt $crackFaceIndices.Count;
         $crackIndex++) {
        $firstVertex = $vertices.Count + $crackIndex * 3 + 1
        $secondVertex = $firstVertex + 1
        $thirdVertex = $firstVertex + 2
        $textureIndex = ($crackIndex % 2) + 3
        $normalIndex = $faces.Count + $crackIndex + 1
        $lines.Add(
            "f $firstVertex/$textureIndex/$normalIndex " +
            "$secondVertex/$textureIndex/$normalIndex " +
            "$thirdVertex/$textureIndex/$normalIndex")
    }

    [System.IO.File]::WriteAllLines($Path, $lines)
}

function Write-FlatIndicatorObj {
    param(
        [string]$Path,
        [string]$MaterialFile,
        [string]$ObjectName,
        [string]$MaterialName
    )

    $content = @"
# Flat meteor timing indicator
mtllib $MaterialFile
o $ObjectName
v -1.000000 -1.000000 0.000000
v 1.000000 -1.000000 0.000000
v -1.000000 1.000000 0.000000
v 1.000000 1.000000 0.000000
vt 1.000000 1.000000
vt 0.000000 0.000000
vt 1.000000 0.000000
vt 0.000000 1.000000
vn 0.000000 0.000000 1.000000
usemtl $MaterialName
s off
f 2/1/1 3/2/1 1/3/1
f 2/1/1 4/4/1 3/2/1
"@

    [System.IO.File]::WriteAllText($Path, $content.TrimStart())
}

function Write-Material {
    param(
        [string]$Path,
        [string]$Name,
        [string]$TextureFile
    )

    $content = @"
newmtl $Name
Ns 8.000000
Ka 1.000000 1.000000 1.000000
Kd 1.000000 1.000000 1.000000
Ks 0.050000 0.050000 0.050000
d 1.000000
illum 2
map_Kd $TextureFile
"@

    [System.IO.File]::WriteAllText($Path, $content.TrimStart())
}

[System.IO.Directory]::CreateDirectory($OutputDirectory) | Out-Null

New-MeteorTexture (Join-Path $OutputDirectory "volcanic_meteor.png")
New-DamageIndicatorTexture `
    (Join-Path $OutputDirectory "meteor_damage_indicator.png")
New-CountdownRingTexture `
    (Join-Path $OutputDirectory "meteor_countdown_ring.png")
New-ImpactFlashTexture `
    (Join-Path $OutputDirectory "meteor_impact_flash.png")
Write-MeteorObj (Join-Path $OutputDirectory "volcanic_meteor.obj")
Write-FlatIndicatorObj `
    (Join-Path $OutputDirectory "meteor_damage_indicator.obj") `
    "meteor_damage_indicator.mtl" `
    "MeteorDamageIndicator" `
    "DamageIndicator"
Write-FlatIndicatorObj `
    (Join-Path $OutputDirectory "meteor_countdown_ring.obj") `
    "meteor_countdown_ring.mtl" `
    "MeteorCountdownRing" `
    "CountdownRing"
Write-FlatIndicatorObj `
    (Join-Path $OutputDirectory "meteor_impact_flash.obj") `
    "meteor_impact_flash.mtl" `
    "MeteorImpactFlash" `
    "ImpactFlash"
Write-Material `
    (Join-Path $OutputDirectory "volcanic_meteor.mtl") `
    "Meteor" `
    "volcanic_meteor.png"
Write-Material `
    (Join-Path $OutputDirectory "meteor_damage_indicator.mtl") `
    "DamageIndicator" `
    "meteor_damage_indicator.png"
Write-Material `
    (Join-Path $OutputDirectory "meteor_countdown_ring.mtl") `
    "CountdownRing" `
    "meteor_countdown_ring.png"
Write-Material `
    (Join-Path $OutputDirectory "meteor_impact_flash.mtl") `
    "ImpactFlash" `
    "meteor_impact_flash.png"

Write-Output "Generated meteor resources in $OutputDirectory"
