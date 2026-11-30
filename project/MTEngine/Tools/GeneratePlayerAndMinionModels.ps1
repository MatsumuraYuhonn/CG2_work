param(
    [string]$ResourceRoot = "Assets/Resources"
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$triangles = [System.Collections.Generic.List[object]]::new()

function New-Point {
    param([double]$X, [double]$Y, [double]$Z)

    return [PSCustomObject]@{ X = $X; Y = $Y; Z = $Z }
}

function New-UV {
    param([double]$U, [double]$V)

    return [PSCustomObject]@{ U = $U; V = $V }
}

function Get-AtlasUV {
    param([string]$Material, [double]$U, [double]$V)

    $minimumU = 0.03
    $minimumV = 0.53

    if ($Material -eq "Energy") {
        $minimumU = 0.53
        $minimumV = 0.53
    }
    elseif ($Material -eq "Armor") {
        $minimumU = 0.03
        $minimumV = 0.03
    }
    elseif ($Material -eq "Dark") {
        $minimumU = 0.53
        $minimumV = 0.03
    }

    return New-UV `
        ($minimumU + $U * 0.44) `
        ($minimumV + $V * 0.44)
}

function Add-Triangle {
    param(
        [string]$Material,
        [object]$A,
        [object]$B,
        [object]$C,
        [object]$UvA,
        [object]$UvB,
        [object]$UvC,
        [object]$Center
    )

    $edgeOneX = $B.X - $A.X
    $edgeOneY = $B.Y - $A.Y
    $edgeOneZ = $B.Z - $A.Z
    $edgeTwoX = $C.X - $A.X
    $edgeTwoY = $C.Y - $A.Y
    $edgeTwoZ = $C.Z - $A.Z
    $normalX = $edgeOneY * $edgeTwoZ - $edgeOneZ * $edgeTwoY
    $normalY = $edgeOneZ * $edgeTwoX - $edgeOneX * $edgeTwoZ
    $normalZ = $edgeOneX * $edgeTwoY - $edgeOneY * $edgeTwoX

    if ($null -ne $Center) {
        $faceCenterX = ($A.X + $B.X + $C.X) / 3.0
        $faceCenterY = ($A.Y + $B.Y + $C.Y) / 3.0
        $faceCenterZ = ($A.Z + $B.Z + $C.Z) / 3.0
        $dot =
            $normalX * ($faceCenterX - $Center.X) +
            $normalY * ($faceCenterY - $Center.Y) +
            $normalZ * ($faceCenterZ - $Center.Z)

        if ($dot -lt 0.0) {
            $pointSwap = $B
            $B = $C
            $C = $pointSwap
            $uvSwap = $UvB
            $UvB = $UvC
            $UvC = $uvSwap
            $normalX = -$normalX
            $normalY = -$normalY
            $normalZ = -$normalZ
        }
    }

    $normalLength = [Math]::Sqrt(
        $normalX * $normalX +
        $normalY * $normalY +
        $normalZ * $normalZ)
    if ($normalLength -le 0.000001) {
        return
    }

    $triangles.Add([PSCustomObject]@{
        Material = $Material
        Points = @($A, $B, $C)
        UVs = @($UvA, $UvB, $UvC)
        Normal = New-Point `
            ($normalX / $normalLength) `
            ($normalY / $normalLength) `
            ($normalZ / $normalLength)
    })
}

function Add-Ellipsoid {
    param(
        [object]$Center,
        [double]$RadiusX,
        [double]$RadiusY,
        [double]$RadiusZ,
        [int]$Segments,
        [int]$Rings,
        [string]$Material
    )

    for ($ring = 0; $ring -lt $Rings; $ring++) {
        $phiOne = [Math]::PI * $ring / $Rings
        $phiTwo = [Math]::PI * ($ring + 1) / $Rings

        for ($segment = 0; $segment -lt $Segments; $segment++) {
            $thetaOne = 2.0 * [Math]::PI * $segment / $Segments
            $thetaTwo = 2.0 * [Math]::PI * ($segment + 1) / $Segments
            $points = @()

            foreach ($angles in @(
                @($phiOne, $thetaOne),
                @($phiOne, $thetaTwo),
                @($phiTwo, $thetaTwo),
                @($phiTwo, $thetaOne))) {
                $phi = $angles[0]
                $theta = $angles[1]
                $points += New-Point `
                    ($Center.X + $RadiusX * [Math]::Sin($phi) * [Math]::Sin($theta)) `
                    ($Center.Y + $RadiusY * [Math]::Cos($phi)) `
                    ($Center.Z + $RadiusZ * [Math]::Sin($phi) * [Math]::Cos($theta))
            }

            $uOne = $segment / [double]$Segments
            $uTwo = ($segment + 1) / [double]$Segments
            $vOne = $ring / [double]$Rings
            $vTwo = ($ring + 1) / [double]$Rings

            if ($ring -gt 0) {
                Add-Triangle $Material `
                    $points[0] $points[1] $points[2] `
                    (Get-AtlasUV $Material $uOne $vOne) `
                    (Get-AtlasUV $Material $uTwo $vOne) `
                    (Get-AtlasUV $Material $uTwo $vTwo) `
                    $Center
            }

            if ($ring -lt $Rings - 1) {
                Add-Triangle $Material `
                    $points[0] $points[2] $points[3] `
                    (Get-AtlasUV $Material $uOne $vOne) `
                    (Get-AtlasUV $Material $uTwo $vTwo) `
                    (Get-AtlasUV $Material $uOne $vTwo) `
                    $Center
            }
        }
    }
}

function Add-Polyhedron {
    param(
        [object[]]$Points,
        [object[]]$Faces,
        [string]$Material,
        [object]$Center
    )

    foreach ($face in $Faces) {
        Add-Triangle $Material `
            $Points[$face[0]] `
            $Points[$face[1]] `
            $Points[$face[2]] `
            (Get-AtlasUV $Material 0.10 0.10) `
            (Get-AtlasUV $Material 0.90 0.10) `
            (Get-AtlasUV $Material 0.50 0.90) `
            $Center
    }
}

function Add-TopRibbon {
    param([object]$Start, [object]$End, [double]$Width)

    $directionX = $End.X - $Start.X
    $directionZ = $End.Z - $Start.Z
    $length = [Math]::Sqrt(
        $directionX * $directionX +
        $directionZ * $directionZ)
    if ($length -le 0.000001) {
        return
    }

    $sideX = -$directionZ / $length * $Width
    $sideZ = $directionX / $length * $Width
    $points = @(
        (New-Point ($Start.X + $sideX) $Start.Y ($Start.Z + $sideZ)),
        (New-Point ($Start.X - $sideX) $Start.Y ($Start.Z - $sideZ)),
        (New-Point ($End.X - $sideX) $End.Y ($End.Z - $sideZ)),
        (New-Point ($End.X + $sideX) $End.Y ($End.Z + $sideZ))
    )
    $center = New-Point `
        (($Start.X + $End.X) / 2.0) `
        (($Start.Y + $End.Y) / 2.0 - 0.2) `
        (($Start.Z + $End.Z) / 2.0)

    Add-Triangle "Energy" `
        $points[0] $points[1] $points[2] `
        (Get-AtlasUV "Energy" 0.0 0.2) `
        (Get-AtlasUV "Energy" 0.0 0.8) `
        (Get-AtlasUV "Energy" 1.0 0.8) `
        $center
    Add-Triangle "Energy" `
        $points[0] $points[2] $points[3] `
        (Get-AtlasUV "Energy" 0.0 0.2) `
        (Get-AtlasUV "Energy" 1.0 0.8) `
        (Get-AtlasUV "Energy" 1.0 0.2) `
        $center
}

function Add-Crater {
    param(
        [double]$CenterX,
        [double]$CenterZ,
        [double]$BottomY,
        [double]$TopY,
        [double]$BottomRadius,
        [double]$TopRadius,
        [int]$Segments
    )

    $center = New-Point $CenterX (($BottomY + $TopY) / 2.0) $CenterZ
    $topCenter = New-Point $CenterX ($TopY - 0.01) $CenterZ

    for ($segment = 0; $segment -lt $Segments; $segment++) {
        $angleOne = 2.0 * [Math]::PI * $segment / $Segments
        $angleTwo = 2.0 * [Math]::PI * ($segment + 1) / $Segments
        $bottomOne = New-Point `
            ($CenterX + $BottomRadius * [Math]::Sin($angleOne)) `
            $BottomY `
            ($CenterZ + $BottomRadius * [Math]::Cos($angleOne))
        $bottomTwo = New-Point `
            ($CenterX + $BottomRadius * [Math]::Sin($angleTwo)) `
            $BottomY `
            ($CenterZ + $BottomRadius * [Math]::Cos($angleTwo))
        $topOne = New-Point `
            ($CenterX + $TopRadius * [Math]::Sin($angleOne)) `
            $TopY `
            ($CenterZ + $TopRadius * [Math]::Cos($angleOne))
        $topTwo = New-Point `
            ($CenterX + $TopRadius * [Math]::Sin($angleTwo)) `
            $TopY `
            ($CenterZ + $TopRadius * [Math]::Cos($angleTwo))

        Add-Triangle "Rock" `
            $bottomOne $bottomTwo $topTwo `
            (Get-AtlasUV "Rock" 0.0 0.0) `
            (Get-AtlasUV "Rock" 1.0 0.0) `
            (Get-AtlasUV "Rock" 1.0 1.0) `
            $center
        Add-Triangle "Rock" `
            $bottomOne $topTwo $topOne `
            (Get-AtlasUV "Rock" 0.0 0.0) `
            (Get-AtlasUV "Rock" 1.0 1.0) `
            (Get-AtlasUV "Rock" 0.0 1.0) `
            $center
        Add-Triangle "Energy" `
            $topCenter $topTwo $topOne `
            (Get-AtlasUV "Energy" 0.5 0.5) `
            (Get-AtlasUV "Energy" 1.0 1.0) `
            (Get-AtlasUV "Energy" 0.0 1.0) `
            (New-Point $CenterX ($TopY + 0.1) $CenterZ)
    }
}

function Add-PlayerFins {
    foreach ($side in @(-1.0, 1.0)) {
        $points = @(
            (New-Point (0.18 * $side) -0.20 0.18),
            (New-Point (0.60 * $side) -0.18 0.08),
            (New-Point (0.32 * $side) -0.20 0.78),
            (New-Point (0.18 * $side) 0.20 0.18),
            (New-Point (0.60 * $side) 0.12 0.08),
            (New-Point (0.32 * $side) 0.12 0.78)
        )
        $faces = @(
            @(0, 2, 1), @(3, 4, 5),
            @(0, 1, 4), @(0, 4, 3),
            @(1, 2, 5), @(1, 5, 4),
            @(2, 0, 3), @(2, 3, 5)
        )
        Add-Polyhedron `
            $points $faces "Armor" `
            (New-Point (0.36 * $side) 0.0 0.35)
    }
}

function Add-MinionBrow {
    $points = @(
        (New-Point -0.43 0.18 0.45),
        (New-Point 0.0 0.08 0.72),
        (New-Point 0.43 0.18 0.45),
        (New-Point -0.38 0.34 0.42),
        (New-Point 0.0 0.22 0.70),
        (New-Point 0.38 0.34 0.42)
    )
    $faces = @(
        @(0, 1, 2), @(3, 5, 4),
        @(0, 3, 4), @(0, 4, 1),
        @(1, 4, 5), @(1, 5, 2),
        @(2, 5, 3), @(2, 3, 0)
    )
    Add-Polyhedron $points $faces "Armor" (New-Point 0.0 0.22 0.5)
}

function Write-ObjModel {
    param(
        [string]$OutputDirectory,
        [string]$BaseName,
        [string]$ObjectName
    )

    New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
    $objPath = Join-Path $OutputDirectory "$BaseName.obj"
    $mtlPath = Join-Path $OutputDirectory "$BaseName.mtl"
    $textureName = "$BaseName.png"
    $invariant = [System.Globalization.CultureInfo]::InvariantCulture
    $lines = [System.Collections.Generic.List[string]]::new()
    $lines.Add("# Generated by Tools/GeneratePlayerAndMinionModels.ps1")
    $lines.Add("# Front direction: +Z; rigid single-object model")
    $lines.Add("mtllib $BaseName.mtl")
    $lines.Add("o $ObjectName")
    $vertexIndex = 1
    $normalIndex = 1

    foreach ($material in @("Rock", "Energy", "Armor", "Dark")) {
        $lines.Add("usemtl $material")
        foreach ($triangle in $triangles) {
            if ($triangle.Material -ne $material) {
                continue
            }

            foreach ($point in $triangle.Points) {
                $lines.Add([string]::Format(
                    $invariant,
                    "v {0:F6} {1:F6} {2:F6}",
                    $point.X,
                    $point.Y,
                    $point.Z))
            }
            foreach ($uv in $triangle.UVs) {
                $lines.Add([string]::Format(
                    $invariant,
                    "vt {0:F6} {1:F6}",
                    $uv.U,
                    $uv.V))
            }
            $normal = $triangle.Normal
            $lines.Add([string]::Format(
                $invariant,
                "vn {0:F6} {1:F6} {2:F6}",
                $normal.X,
                $normal.Y,
                $normal.Z))
            $lines.Add([string]::Format(
                $invariant,
                "f {0}/{0}/{3} {1}/{1}/{3} {2}/{2}/{3}",
                $vertexIndex,
                $vertexIndex + 1,
                $vertexIndex + 2,
                $normalIndex))
            $vertexIndex += 3
            $normalIndex++
        }
    }

    [System.IO.File]::WriteAllLines(
        $objPath,
        $lines,
        [System.Text.UTF8Encoding]::new($false))

    $mtlLines = [System.Collections.Generic.List[string]]::new()
    foreach ($material in @("Rock", "Energy", "Armor", "Dark")) {
        $mtlLines.Add("newmtl $material")
        $mtlLines.Add("Ns 32.000000")
        $mtlLines.Add("Ka 1.000000 1.000000 1.000000")
        $mtlLines.Add("Kd 1.000000 1.000000 1.000000")
        $mtlLines.Add("Ks 0.100000 0.100000 0.100000")
        $mtlLines.Add("d 1.000000")
        $mtlLines.Add("illum 2")
        $mtlLines.Add("map_Kd $textureName")
        $mtlLines.Add("")
    }
    [System.IO.File]::WriteAllLines(
        $mtlPath,
        $mtlLines,
        [System.Text.UTF8Encoding]::new($false))

    Write-Output "Generated $objPath ($($triangles.Count) triangles)"
    Write-Output "Generated $mtlPath"
}

function Write-AtlasTexture {
    param(
        [string]$Path,
        [System.Drawing.Color]$RockColor,
        [System.Drawing.Color]$EnergyColor,
        [System.Drawing.Color]$EnergyDarkColor
    )

    $bitmap = [System.Drawing.Bitmap]::new(512, 512)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $random = [System.Random]::new(6217)

    try {
        $graphics.Clear([System.Drawing.Color]::FromArgb(24, 18, 23))
        $rockBrush = [System.Drawing.SolidBrush]::new($RockColor)
        $graphics.FillRectangle($rockBrush, 0, 0, 256, 256)
        $rockBrush.Dispose()

        for ($index = 0; $index -lt 45; $index++) {
            $offset = $random.Next(-18, 19)
            $red = [Math]::Max(0, [Math]::Min(255, $RockColor.R + $offset))
            $green = [Math]::Max(0, [Math]::Min(255, $RockColor.G + $offset))
            $blue = [Math]::Max(0, [Math]::Min(255, $RockColor.B + $offset))
            $brush = [System.Drawing.SolidBrush]::new(
                [System.Drawing.Color]::FromArgb($red, $green, $blue))
            $x = $random.Next(-20, 230)
            $y = $random.Next(-20, 230)
            $size = $random.Next(30, 80)
            $points = [System.Drawing.Point[]]@(
                [System.Drawing.Point]::new($x, $y + $size / 3),
                [System.Drawing.Point]::new($x + $size / 3, $y),
                [System.Drawing.Point]::new($x + $size, $y + $size / 4),
                [System.Drawing.Point]::new($x + $size * 3 / 4, $y + $size),
                [System.Drawing.Point]::new($x + $size / 5, $y + $size * 4 / 5)
            )
            $graphics.FillPolygon($brush, $points)
            $brush.Dispose()
        }

        $energyRectangle = [System.Drawing.Rectangle]::new(256, 0, 256, 256)
        $energyBrush = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
            $energyRectangle,
            [System.Drawing.Color]::White,
            $EnergyColor,
            45.0)
        $graphics.FillRectangle($energyBrush, $energyRectangle)
        $energyBrush.Dispose()
        for ($radius = 110; $radius -ge 20; $radius -= 18) {
            $pen = [System.Drawing.Pen]::new($EnergyDarkColor, 5.0)
            $graphics.DrawEllipse(
                $pen,
                384 - $radius,
                128 - $radius,
                $radius * 2,
                $radius * 2)
            $pen.Dispose()
        }

        $armorRectangle = [System.Drawing.Rectangle]::new(0, 256, 256, 256)
        $armorBrush = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
            $armorRectangle,
            [System.Drawing.Color]::FromArgb(234, 216, 184),
            [System.Drawing.Color]::FromArgb(139, 107, 82),
            25.0)
        $graphics.FillRectangle($armorBrush, $armorRectangle)
        $armorBrush.Dispose()

        $darkBrush = [System.Drawing.SolidBrush]::new($EnergyDarkColor)
        $graphics.FillRectangle($darkBrush, 256, 256, 256, 256)
        $darkBrush.Dispose()
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }

    Write-Output "Generated $Path"
}

function Draw-ModelView {
    param(
        [System.Drawing.Graphics]$Graphics,
        [int]$CenterX,
        [int]$CenterY,
        [double]$Scale,
        [double]$Yaw,
        [double]$Pitch,
        [string]$Label,
        [System.Drawing.Color]$EnergyColor
    )

    $cosYaw = [Math]::Cos($Yaw)
    $sinYaw = [Math]::Sin($Yaw)
    $cosPitch = [Math]::Cos($Pitch)
    $sinPitch = [Math]::Sin($Pitch)
    $faces = [System.Collections.Generic.List[object]]::new()

    foreach ($triangle in $triangles) {
        $screenPoints = [System.Collections.Generic.List[System.Drawing.PointF]]::new()
        $depth = 0.0
        foreach ($point in $triangle.Points) {
            $viewX = $cosYaw * $point.X + $sinYaw * $point.Z
            $yawDepth = -$sinYaw * $point.X + $cosYaw * $point.Z
            $viewY = $cosPitch * $point.Y - $sinPitch * $yawDepth
            $viewDepth = $sinPitch * $point.Y + $cosPitch * $yawDepth
            $screenPoints.Add([System.Drawing.PointF]::new(
                $CenterX + $viewX * $Scale,
                $CenterY - $viewY * $Scale))
            $depth += $viewDepth
        }

        $normal = $triangle.Normal
        $normalX = $cosYaw * $normal.X + $sinYaw * $normal.Z
        $normalYawDepth = -$sinYaw * $normal.X + $cosYaw * $normal.Z
        $normalY = $cosPitch * $normal.Y - $sinPitch * $normalYawDepth
        $normalDepth =
            $sinPitch * $normal.Y +
            $cosPitch * $normalYawDepth
        if ($normalDepth -le 0.01) {
            continue
        }

        $brightness =
            0.52 +
            0.20 * $normalX +
            0.40 * $normalY +
            0.18 * $normalDepth
        if ($brightness -lt 0.35) {
            $brightness = 0.35
        }
        if ($brightness -gt 1.0) {
            $brightness = 1.0
        }

        $color = [System.Drawing.Color]::FromArgb(55, 45, 58)
        if ($triangle.Material -eq "Energy") {
            $color = $EnergyColor
            $brightness = [Math]::Max($brightness, 0.82)
        }
        elseif ($triangle.Material -eq "Armor") {
            $color = [System.Drawing.Color]::FromArgb(218, 194, 159)
        }

        $faceColor = [System.Drawing.Color]::FromArgb(
            [int]($color.R * $brightness),
            [int]($color.G * $brightness),
            [int]($color.B * $brightness))
        $faces.Add([PSCustomObject]@{
            Depth = $depth / 3.0
            Points = $screenPoints.ToArray()
            Color = $faceColor
        })
    }

    foreach ($face in ($faces | Sort-Object Depth)) {
        $brush = [System.Drawing.SolidBrush]::new($face.Color)
        $Graphics.FillPolygon($brush, $face.Points)
        $brush.Dispose()
    }

    $font = [System.Drawing.Font]::new(
        "Segoe UI",
        13.0,
        [System.Drawing.FontStyle]::Bold)
    $brush = [System.Drawing.SolidBrush]::new(
        [System.Drawing.Color]::FromArgb(65, 50, 56))
    $labelSize = $Graphics.MeasureString($Label, $font)
    $Graphics.DrawString(
        $Label,
        $font,
        $brush,
        $CenterX - $labelSize.Width / 2.0,
        390)
    $brush.Dispose()
    $font.Dispose()
}

function Write-ModelPreview {
    param([string]$Path, [string]$Title, [bool]$UseOrangeEnergy)

    $energyColor = [System.Drawing.Color]::FromArgb(20, 220, 235)
    if ($UseOrangeEnergy) {
        $energyColor = [System.Drawing.Color]::FromArgb(255, 82, 8)
    }

    $bitmap = [System.Drawing.Bitmap]::new(1200, 440)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $graphics.Clear([System.Drawing.Color]::FromArgb(242, 238, 235))

    try {
        Draw-ModelView $graphics 240 315 270.0 (-0.55) (-0.25) "THREE-QUARTER" $energyColor
        Draw-ModelView $graphics 610 315 270.0 0.0 0.0 "FRONT (+Z)" $energyColor
        Draw-ModelView $graphics 965 215 255.0 0.0 ([Math]::PI / 2.0) "TOP" $energyColor

        $font = [System.Drawing.Font]::new(
            "Segoe UI",
            20.0,
            [System.Drawing.FontStyle]::Bold)
        $brush = [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb(50, 38, 44))
        $graphics.DrawString($Title, $font, $brush, 30, 22)
        $brush.Dispose()
        $font.Dispose()
        $bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    }
    finally {
        $graphics.Dispose()
        $bitmap.Dispose()
    }

    Write-Output "Generated $Path"
}

# Azure Core Striker
$playerDirectory = Join-Path $ResourceRoot "player_core"
$triangles.Clear()
Add-Ellipsoid (New-Point 0.0 0.0 0.0) 0.70 0.32 0.78 14 6 "Rock"
Add-Ellipsoid (New-Point 0.0 -0.02 0.76) 0.18 0.18 0.12 10 4 "Energy"
Add-PlayerFins

$diamondCenter = New-Point 0.0 0.35 0.08
$diamondPoints = @(
    (New-Point 0.0 0.352 0.58),
    (New-Point 0.27 0.352 0.08),
    (New-Point 0.0 0.352 -0.30),
    (New-Point -0.27 0.352 0.08)
)
Add-Triangle "Energy" `
    $diamondPoints[0] $diamondPoints[1] $diamondPoints[2] `
    (Get-AtlasUV "Energy" 0.5 1.0) `
    (Get-AtlasUV "Energy" 1.0 0.5) `
    (Get-AtlasUV "Energy" 0.5 0.0) `
    (New-Point 0.0 0.1 0.08)
Add-Triangle "Energy" `
    $diamondPoints[0] $diamondPoints[2] $diamondPoints[3] `
    (Get-AtlasUV "Energy" 0.5 1.0) `
    (Get-AtlasUV "Energy" 0.5 0.0) `
    (Get-AtlasUV "Energy" 0.0 0.5) `
    (New-Point 0.0 0.1 0.08)
Add-TopRibbon (New-Point -0.58 0.20 -0.15) (New-Point -0.50 0.18 0.28) 0.022
Add-TopRibbon (New-Point 0.58 0.20 -0.15) (New-Point 0.50 0.18 0.28) 0.022
Write-ObjModel $playerDirectory "azure_core_striker" "AzureCoreStriker"
Write-AtlasTexture `
    (Join-Path $playerDirectory "azure_core_striker.png") `
    ([System.Drawing.Color]::FromArgb(48, 48, 61)) `
    ([System.Drawing.Color]::FromArgb(10, 220, 238)) `
    ([System.Drawing.Color]::FromArgb(6, 76, 96))
Write-ModelPreview `
    (Join-Path $playerDirectory "azure_core_striker_preview.png") `
    "AZURE CORE STRIKER" `
    $false

# Cinder Coreling
$minionDirectory = Join-Path $ResourceRoot "minion"
$triangles.Clear()
Add-Ellipsoid (New-Point 0.0 0.28 0.0) 0.50 0.28 0.60 12 5 "Rock"
Add-Ellipsoid (New-Point 0.0 0.20 0.57) 0.14 0.14 0.09 10 4 "Energy"
Add-MinionBrow
Add-Crater 0.0 -0.10 0.48 0.69 0.13 0.10 8
Add-TopRibbon (New-Point 0.0 0.565 -0.03) (New-Point 0.0 0.51 0.33) 0.025
Add-TopRibbon (New-Point 0.0 0.565 -0.03) (New-Point -0.30 0.48 -0.25) 0.022
Add-TopRibbon (New-Point 0.0 0.565 -0.03) (New-Point 0.30 0.48 -0.25) 0.022
Write-ObjModel $minionDirectory "cinder_coreling" "CinderCoreling"
Write-AtlasTexture `
    (Join-Path $minionDirectory "cinder_coreling.png") `
    ([System.Drawing.Color]::FromArgb(58, 35, 48)) `
    ([System.Drawing.Color]::FromArgb(255, 82, 8)) `
    ([System.Drawing.Color]::FromArgb(112, 28, 12))
Write-ModelPreview `
    (Join-Path $minionDirectory "cinder_coreling_preview.png") `
    "CINDER CORELING" `
    $true
