param(
    [string]$OutputDirectory = "Assets/Resources/boss"
)

$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$triangles = [System.Collections.Generic.List[object]]::new()

function New-Point {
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

function New-UV {
    param(
        [double]$U,
        [double]$V
    )

    return [PSCustomObject]@{
        U = $U
        V = $V
    }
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
        $outwardX = $faceCenterX - $Center.X
        $outwardY = $faceCenterY - $Center.Y
        $outwardZ = $faceCenterZ - $Center.Z
        $outwardDot =
            $normalX * $outwardX +
            $normalY * $outwardY +
            $normalZ * $outwardZ

        if ($outwardDot -lt 0.0) {
            $swapPoint = $B
            $B = $C
            $C = $swapPoint

            $swapUv = $UvB
            $UvB = $UvC
            $UvC = $swapUv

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

    $normal = New-Point `
        ($normalX / $normalLength) `
        ($normalY / $normalLength) `
        ($normalZ / $normalLength)

    $triangles.Add([PSCustomObject]@{
        Material = $Material
        Points = @($A, $B, $C)
        UVs = @($UvA, $UvB, $UvC)
        Normal = $normal
    })
}

function Get-MaterialUV {
    param(
        [string]$Material,
        [double]$U,
        [double]$V
    )

    $minimumU = 0.03
    # Model.cpp flips OBJ V coordinates while loading. The source image uses
    # top-left image coordinates, so the atlas rows are intentionally reversed
    # here to select the expected image quadrant at runtime.
    $minimumV = 0.53
    $width = 0.44
    $height = 0.44

    if ($Material -eq "Magma") {
        $minimumU = 0.53
        $minimumV = 0.53
    }
    elseif ($Material -eq "Horn") {
        $minimumU = 0.03
        $minimumV = 0.03
    }
    elseif ($Material -eq "Crater") {
        $minimumU = 0.53
        $minimumV = 0.03
    }

    return New-UV `
        ($minimumU + $U * $width) `
        ($minimumV + $V * $height)
}

function Add-Ellipsoid {
    param(
        [object]$Center,
        [double]$RadiusX,
        [double]$RadiusY,
        [double]$RadiusZ,
        [int]$Segments,
        [int]$Rings,
        [string]$Material,
        [double]$AngleOffset = 0.0
    )

    for ($ring = 0; $ring -lt $Rings; $ring++) {
        $phiOne = [Math]::PI * $ring / $Rings
        $phiTwo = [Math]::PI * ($ring + 1) / $Rings

        for ($segment = 0; $segment -lt $Segments; $segment++) {
            $thetaOne =
                2.0 * [Math]::PI * $segment / $Segments +
                $AngleOffset
            $thetaTwo =
                2.0 * [Math]::PI * ($segment + 1) / $Segments +
                $AngleOffset

            $pointOne = New-Point `
                ($Center.X + $RadiusX * [Math]::Sin($phiOne) * [Math]::Sin($thetaOne)) `
                ($Center.Y + $RadiusY * [Math]::Cos($phiOne)) `
                ($Center.Z + $RadiusZ * [Math]::Sin($phiOne) * [Math]::Cos($thetaOne))
            $pointTwo = New-Point `
                ($Center.X + $RadiusX * [Math]::Sin($phiOne) * [Math]::Sin($thetaTwo)) `
                ($Center.Y + $RadiusY * [Math]::Cos($phiOne)) `
                ($Center.Z + $RadiusZ * [Math]::Sin($phiOne) * [Math]::Cos($thetaTwo))
            $pointThree = New-Point `
                ($Center.X + $RadiusX * [Math]::Sin($phiTwo) * [Math]::Sin($thetaTwo)) `
                ($Center.Y + $RadiusY * [Math]::Cos($phiTwo)) `
                ($Center.Z + $RadiusZ * [Math]::Sin($phiTwo) * [Math]::Cos($thetaTwo))
            $pointFour = New-Point `
                ($Center.X + $RadiusX * [Math]::Sin($phiTwo) * [Math]::Sin($thetaOne)) `
                ($Center.Y + $RadiusY * [Math]::Cos($phiTwo)) `
                ($Center.Z + $RadiusZ * [Math]::Sin($phiTwo) * [Math]::Cos($thetaOne))

            $uOne = $segment / [double]$Segments
            $uTwo = ($segment + 1) / [double]$Segments
            $vOne = $ring / [double]$Rings
            $vTwo = ($ring + 1) / [double]$Rings

            if ($ring -gt 0) {
                Add-Triangle `
                    $Material `
                    $pointOne `
                    $pointTwo `
                    $pointThree `
                    (Get-MaterialUV $Material $uOne $vOne) `
                    (Get-MaterialUV $Material $uTwo $vOne) `
                    (Get-MaterialUV $Material $uTwo $vTwo) `
                    $Center
            }

            if ($ring -lt $Rings - 1) {
                Add-Triangle `
                    $Material `
                    $pointOne `
                    $pointThree `
                    $pointFour `
                    (Get-MaterialUV $Material $uOne $vOne) `
                    (Get-MaterialUV $Material $uTwo $vTwo) `
                    (Get-MaterialUV $Material $uOne $vTwo) `
                    $Center
            }
        }
    }
}

function Add-Torus {
    param(
        [object]$Center,
        [double]$MajorRadius,
        [double]$MinorRadius,
        [int]$MajorSegments,
        [int]$MinorSegments,
        [string]$Material
    )

    for ($major = 0; $major -lt $MajorSegments; $major++) {
        $majorOne = 2.0 * [Math]::PI * $major / $MajorSegments
        $majorTwo = 2.0 * [Math]::PI * ($major + 1) / $MajorSegments

        for ($minor = 0; $minor -lt $MinorSegments; $minor++) {
            $minorOne = 2.0 * [Math]::PI * $minor / $MinorSegments
            $minorTwo = 2.0 * [Math]::PI * ($minor + 1) / $MinorSegments

            $points = @()
            foreach ($angles in @(
                @($majorOne, $minorOne),
                @($majorTwo, $minorOne),
                @($majorTwo, $minorTwo),
                @($majorOne, $minorTwo))) {
                $majorAngle = $angles[0]
                $minorAngle = $angles[1]
                $ringRadius =
                    $MajorRadius +
                    $MinorRadius * [Math]::Cos($minorAngle)
                $points += New-Point `
                    ($Center.X + $ringRadius * [Math]::Cos($majorAngle)) `
                    ($Center.Y + $ringRadius * [Math]::Sin($majorAngle)) `
                    ($Center.Z + $MinorRadius * [Math]::Sin($minorAngle))
            }

            $uOne = $major / [double]$MajorSegments
            $uTwo = ($major + 1) / [double]$MajorSegments
            $vOne = $minor / [double]$MinorSegments
            $vTwo = ($minor + 1) / [double]$MinorSegments

            Add-Triangle `
                $Material `
                $points[0] `
                $points[1] `
                $points[2] `
                (Get-MaterialUV $Material $uOne $vOne) `
                (Get-MaterialUV $Material $uTwo $vOne) `
                (Get-MaterialUV $Material $uTwo $vTwo) `
                $Center
            Add-Triangle `
                $Material `
                $points[0] `
                $points[2] `
                $points[3] `
                (Get-MaterialUV $Material $uOne $vOne) `
                (Get-MaterialUV $Material $uTwo $vTwo) `
                (Get-MaterialUV $Material $uOne $vTwo) `
                $Center
        }
    }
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

        $uOne = $segment / [double]$Segments
        $uTwo = ($segment + 1) / [double]$Segments

        Add-Triangle `
            "Rock" `
            $bottomOne `
            $bottomTwo `
            $topTwo `
            (Get-MaterialUV "Rock" $uOne 0.0) `
            (Get-MaterialUV "Rock" $uTwo 0.0) `
            (Get-MaterialUV "Rock" $uTwo 1.0) `
            $center
        Add-Triangle `
            "Rock" `
            $bottomOne `
            $topTwo `
            $topOne `
            (Get-MaterialUV "Rock" $uOne 0.0) `
            (Get-MaterialUV "Rock" $uTwo 1.0) `
            (Get-MaterialUV "Rock" $uOne 1.0) `
            $center

        $topCenter = New-Point $CenterX ($TopY - 0.01) $CenterZ
        Add-Triangle `
            "Crater" `
            $topCenter `
            $topTwo `
            $topOne `
            (Get-MaterialUV "Crater" 0.5 0.5) `
            (Get-MaterialUV "Crater" 1.0 1.0) `
            (Get-MaterialUV "Crater" 0.0 1.0) `
            (New-Point $CenterX ($TopY + 0.1) $CenterZ)

        # A broad fixed rim keeps each crater readable from the gameplay camera.
        $rimRadius = $TopRadius + 0.055
        $rimOne = New-Point `
            ($CenterX + $rimRadius * [Math]::Sin($angleOne)) `
            ($TopY + 0.008) `
            ($CenterZ + $rimRadius * [Math]::Cos($angleOne))
        $rimTwo = New-Point `
            ($CenterX + $rimRadius * [Math]::Sin($angleTwo)) `
            ($TopY + 0.008) `
            ($CenterZ + $rimRadius * [Math]::Cos($angleTwo))
        Add-Triangle `
            "Horn" `
            $topOne `
            $topTwo `
            $rimTwo `
            (Get-MaterialUV "Horn" $uOne 0.25) `
            (Get-MaterialUV "Horn" $uTwo 0.25) `
            (Get-MaterialUV "Horn" $uTwo 0.75) `
            (New-Point $CenterX ($TopY - 0.2) $CenterZ)
        Add-Triangle `
            "Horn" `
            $topOne `
            $rimTwo `
            $rimOne `
            (Get-MaterialUV "Horn" $uOne 0.25) `
            (Get-MaterialUV "Horn" $uTwo 0.75) `
            (Get-MaterialUV "Horn" $uOne 0.75) `
            (New-Point $CenterX ($TopY - 0.2) $CenterZ)
    }
}

function Add-Wedge {
    param(
        [double]$Side
    )

    $outerX = 0.58 * $Side
    $innerX = 0.12 * $Side
    $centerX = 0.36 * $Side
    $points = @(
        (New-Point $outerX 0.48 0.48),
        (New-Point $innerX 0.31 0.92),
        (New-Point $centerX 0.69 0.57),
        (New-Point $outerX 0.48 0.68),
        (New-Point $innerX 0.31 1.00),
        (New-Point $centerX 0.69 0.72)
    )
    $faces = @(
        @(0, 2, 1),
        @(3, 4, 5),
        @(0, 3, 5),
        @(0, 5, 2),
        @(1, 2, 5),
        @(1, 5, 4),
        @(0, 1, 4),
        @(0, 4, 3)
    )
    $center = New-Point $centerX 0.5 0.72

    foreach ($face in $faces) {
        Add-Triangle `
            "Horn" `
            $points[$face[0]] `
            $points[$face[1]] `
            $points[$face[2]] `
            (Get-MaterialUV "Horn" 0.1 0.1) `
            (Get-MaterialUV "Horn" 0.9 0.1) `
            (Get-MaterialUV "Horn" 0.5 0.9) `
            $center
    }
}

function Add-TopRibbon {
    param(
        [object]$Start,
        [object]$End,
        [double]$Width
    )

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
    $pointOne = New-Point `
        ($Start.X + $sideX) `
        $Start.Y `
        ($Start.Z + $sideZ)
    $pointTwo = New-Point `
        ($Start.X - $sideX) `
        $Start.Y `
        ($Start.Z - $sideZ)
    $pointThree = New-Point `
        ($End.X - $sideX) `
        $End.Y `
        ($End.Z - $sideZ)
    $pointFour = New-Point `
        ($End.X + $sideX) `
        $End.Y `
        ($End.Z + $sideZ)
    $center = New-Point `
        (($Start.X + $End.X) / 2.0) `
        (($Start.Y + $End.Y) / 2.0 - 0.2) `
        (($Start.Z + $End.Z) / 2.0)

    Add-Triangle `
        "Magma" `
        $pointOne `
        $pointTwo `
        $pointThree `
        (Get-MaterialUV "Magma" 0.0 0.25) `
        (Get-MaterialUV "Magma" 0.0 0.75) `
        (Get-MaterialUV "Magma" 1.0 0.75) `
        $center
    Add-Triangle `
        "Magma" `
        $pointOne `
        $pointThree `
        $pointFour `
        (Get-MaterialUV "Magma" 0.0 0.25) `
        (Get-MaterialUV "Magma" 1.0 0.75) `
        (Get-MaterialUV "Magma" 1.0 0.25) `
        $center
}

# Low, collision-friendly main shell. The front of the boss is +Z.
Add-Ellipsoid `
    (New-Point 0.0 0.43 0.0) `
    0.92 `
    0.43 `
    0.78 `
    14 `
    6 `
    "Rock" `
    ([Math]::PI / 14.0)

# The projectile source and visual weak point are close to the existing 0.5-unit
# enemy projectile spawn height after the scene scale is applied.
Add-Ellipsoid `
    (New-Point 0.0 0.27 0.75) `
    0.25 `
    0.25 `
    0.13 `
    12 `
    5 `
    "Magma"
Add-Torus `
    (New-Point 0.0 0.31 0.73) `
    0.25 `
    0.06 `
    12 `
    4 `
    "Rock"

# Fixed V-shaped ram plates make the charge direction readable.
Add-Wedge -1.0
Add-Wedge 1.0

# Three fixed craters communicate the meteor attack without requiring animation.
Add-Crater 0.0 -0.12 0.68 1.04 0.22 0.17 8
Add-Crater -0.48 -0.08 0.62 0.94 0.17 0.12 8
Add-Crater 0.48 -0.08 0.62 0.94 0.17 0.12 8

# Raised magma seams add a clear attack motif to the previously plain upper shell.
# Every strip intersects the body and is baked into the same rigid OBJ.
Add-TopRibbon `
    (New-Point 0.0 0.865 0.02) `
    (New-Point -0.08 0.83 0.25) `
    0.030
Add-TopRibbon `
    (New-Point -0.08 0.83 0.25) `
    (New-Point 0.04 0.73 0.50) `
    0.027
Add-TopRibbon `
    (New-Point -0.08 0.85 0.08) `
    (New-Point -0.30 0.81 0.12) `
    0.028
Add-TopRibbon `
    (New-Point -0.30 0.81 0.12) `
    (New-Point -0.55 0.68 0.25) `
    0.025
Add-TopRibbon `
    (New-Point 0.05 0.86 0.05) `
    (New-Point 0.29 0.81 0.13) `
    0.028
Add-TopRibbon `
    (New-Point 0.29 0.81 0.13) `
    (New-Point 0.56 0.67 0.24) `
    0.025
Add-TopRibbon `
    (New-Point 0.0 0.87 -0.02) `
    (New-Point 0.10 0.81 -0.31) `
    0.030
Add-TopRibbon `
    (New-Point 0.10 0.81 -0.31) `
    (New-Point -0.02 0.67 -0.57) `
    0.025

# Embedded magma pores suggest the minion summon points. They intersect the shell
# and remain part of the same rigid OBJ asset.
foreach ($pore in @(
    @(-0.58, 0.20, 0.43),
    @(0.58, 0.20, 0.43),
    @(-0.70, 0.20, 0.18),
    @(0.70, 0.20, 0.18))) {
    Add-Ellipsoid `
        (New-Point $pore[0] $pore[1] $pore[2]) `
        0.09 `
        0.09 `
        0.06 `
        8 `
        4 `
        "Magma"
}

New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null

$objPath = Join-Path $OutputDirectory "volcanic_boss.obj"
$mtlPath = Join-Path $OutputDirectory "volcanic_boss.mtl"
$texturePath = Join-Path $OutputDirectory "volcanic_boss.png"

$invariant = [System.Globalization.CultureInfo]::InvariantCulture
$objLines = [System.Collections.Generic.List[string]]::new()
$objLines.Add("# Generated by Tools/GenerateVolcanicBossModel.ps1")
$objLines.Add("# Front direction: +Z; rigid single-object boss model")
$objLines.Add("mtllib volcanic_boss.mtl")
$objLines.Add("o VolcanicCoreBehemoth")

$vertexIndex = 1
foreach ($material in @("Rock", "Magma", "Horn", "Crater")) {
    $objLines.Add("usemtl $material")

    foreach ($triangle in $triangles) {
        if ($triangle.Material -ne $material) {
            continue
        }

        foreach ($point in $triangle.Points) {
            $objLines.Add([string]::Format(
                $invariant,
                "v {0:F6} {1:F6} {2:F6}",
                $point.X,
                $point.Y,
                $point.Z))
        }

        foreach ($uv in $triangle.UVs) {
            $objLines.Add([string]::Format(
                $invariant,
                "vt {0:F6} {1:F6}",
                $uv.U,
                $uv.V))
        }

        $normal = $triangle.Normal
        $objLines.Add([string]::Format(
            $invariant,
            "vn {0:F6} {1:F6} {2:F6}",
            $normal.X,
            $normal.Y,
            $normal.Z))
        $objLines.Add([string]::Format(
            $invariant,
            "f {0}/{0}/{3} {1}/{1}/{3} {2}/{2}/{3}",
            $vertexIndex,
            $vertexIndex + 1,
            $vertexIndex + 2,
            [int](($vertexIndex + 2) / 3)))
        $vertexIndex += 3
    }
}

[System.IO.File]::WriteAllLines(
    $objPath,
    $objLines,
    [System.Text.UTF8Encoding]::new($false))

$mtlLines = @(
    "# Materials for the rigid volcanic boss",
    "newmtl Rock",
    "Ns 32.000000",
    "Ka 1.000000 1.000000 1.000000",
    "Kd 1.000000 1.000000 1.000000",
    "Ks 0.100000 0.100000 0.100000",
    "d 1.000000",
    "illum 2",
    "map_Kd volcanic_boss.png",
    "",
    "newmtl Magma",
    "Ns 16.000000",
    "Ka 1.000000 1.000000 1.000000",
    "Kd 1.000000 1.000000 1.000000",
    "Ks 0.200000 0.200000 0.200000",
    "d 1.000000",
    "illum 2",
    "map_Kd volcanic_boss.png",
    "",
    "newmtl Horn",
    "Ns 48.000000",
    "Ka 1.000000 1.000000 1.000000",
    "Kd 1.000000 1.000000 1.000000",
    "Ks 0.150000 0.150000 0.150000",
    "d 1.000000",
    "illum 2",
    "map_Kd volcanic_boss.png",
    "",
    "newmtl Crater",
    "Ns 8.000000",
    "Ka 1.000000 1.000000 1.000000",
    "Kd 1.000000 1.000000 1.000000",
    "Ks 0.050000 0.050000 0.050000",
    "d 1.000000",
    "illum 2",
    "map_Kd volcanic_boss.png"
)
[System.IO.File]::WriteAllLines(
    $mtlPath,
    $mtlLines,
    [System.Text.UTF8Encoding]::new($false))

$bitmap = [System.Drawing.Bitmap]::new(512, 512)
$graphics = [System.Drawing.Graphics]::FromImage($bitmap)
$graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$random = [System.Random]::new(8842)

try {
    $graphics.Clear([System.Drawing.Color]::FromArgb(28, 18, 22))

    # Rock quadrant.
    $graphics.FillRectangle(
        [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb(55, 34, 42)),
        0,
        0,
        256,
        256)
    for ($index = 0; $index -lt 55; $index++) {
        $red = $random.Next(48, 83)
        $green = $random.Next(29, 50)
        $blue = $random.Next(35, 57)
        $brush = [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb($red, $green, $blue))
        $x = $random.Next(-20, 235)
        $y = $random.Next(-20, 235)
        $size = $random.Next(24, 75)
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

    # Magma quadrant.
    $magmaRectangle = [System.Drawing.Rectangle]::new(256, 0, 256, 256)
    $magmaBrush = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
        $magmaRectangle,
        [System.Drawing.Color]::FromArgb(255, 214, 37),
        [System.Drawing.Color]::FromArgb(223, 45, 8),
        45.0)
    $graphics.FillRectangle($magmaBrush, $magmaRectangle)
    $magmaBrush.Dispose()
    for ($index = 0; $index -lt 28; $index++) {
        $pen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb(130, 80, 18, 5),
            $random.Next(3, 9))
        $startX = $random.Next(260, 508)
        $startY = $random.Next(4, 252)
        $endX = $startX + $random.Next(-55, 56)
        $endY = $startY + $random.Next(-55, 56)
        $graphics.DrawLine($pen, $startX, $startY, $endX, $endY)
        $pen.Dispose()
    }

    # Horn quadrant.
    $hornRectangle = [System.Drawing.Rectangle]::new(0, 256, 256, 256)
    $hornBrush = [System.Drawing.Drawing2D.LinearGradientBrush]::new(
        $hornRectangle,
        [System.Drawing.Color]::FromArgb(228, 207, 172),
        [System.Drawing.Color]::FromArgb(139, 105, 80),
        20.0)
    $graphics.FillRectangle($hornBrush, $hornRectangle)
    $hornBrush.Dispose()
    for ($index = 0; $index -lt 18; $index++) {
        $pen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb(80, 82, 55, 46),
            2.0)
        $y = 270 + $index * 13
        $graphics.DrawLine($pen, 5, $y, 250, $y + $random.Next(-8, 9))
        $pen.Dispose()
    }

    # Dark crater quadrant with orange heat rings.
    $graphics.FillRectangle(
        [System.Drawing.SolidBrush]::new(
            [System.Drawing.Color]::FromArgb(23, 12, 15)),
        256,
        256,
        256,
        256)
    for ($radius = 110; $radius -ge 20; $radius -= 18) {
        $alpha = 55 + (110 - $radius)
        if ($alpha -gt 210) {
            $alpha = 210
        }
        $pen = [System.Drawing.Pen]::new(
            [System.Drawing.Color]::FromArgb($alpha, 255, 82, 8),
            5.0)
        $graphics.DrawEllipse(
            $pen,
            384 - $radius,
            384 - $radius,
            $radius * 2,
            $radius * 2)
        $pen.Dispose()
    }

    $bitmap.Save($texturePath, [System.Drawing.Imaging.ImageFormat]::Png)
}
finally {
    $graphics.Dispose()
    $bitmap.Dispose()
}

function Render-ModelView {
    param(
        [System.Drawing.Graphics]$TargetGraphics,
        [int]$CenterX,
        [int]$GroundY,
        [double]$Scale,
        [double]$Yaw,
        [double]$Pitch,
        [string]$Label,
        [int]$LabelY
    )

    $cosYaw = [Math]::Cos($Yaw)
    $sinYaw = [Math]::Sin($Yaw)
    $cosPitch = [Math]::Cos($Pitch)
    $sinPitch = [Math]::Sin($Pitch)
    $renderFaces = [System.Collections.Generic.List[object]]::new()

    foreach ($triangle in $triangles) {
        $projectedPoints = [System.Collections.Generic.List[System.Drawing.PointF]]::new()
        $depth = 0.0

        foreach ($point in $triangle.Points) {
            $viewX = $cosYaw * $point.X + $sinYaw * $point.Z
            $yawDepth = -$sinYaw * $point.X + $cosYaw * $point.Z
            $viewY = $cosPitch * $point.Y - $sinPitch * $yawDepth
            $viewDepth = $sinPitch * $point.Y + $cosPitch * $yawDepth
            $screenX = $CenterX + $viewX * $Scale
            $screenY = $GroundY - $viewY * $Scale
            $projectedPoints.Add(
                [System.Drawing.PointF]::new($screenX, $screenY))
            $depth += $viewDepth
        }

        $normal = $triangle.Normal
        $normalViewX = $cosYaw * $normal.X + $sinYaw * $normal.Z
        $normalYawDepth = -$sinYaw * $normal.X + $cosYaw * $normal.Z
        $normalViewY = $cosPitch * $normal.Y - $sinPitch * $normalYawDepth
        $normalViewDepth =
            $sinPitch * $normal.Y +
            $cosPitch * $normalYawDepth

        if ($normalViewDepth -le 0.01) {
            continue
        }

        $brightness =
            0.50 +
            0.22 * $normalViewX +
            0.42 * $normalViewY +
            0.20 * $normalViewDepth
        if ($brightness -lt 0.32) {
            $brightness = 0.32
        }
        if ($brightness -gt 1.0) {
            $brightness = 1.0
        }

        $baseColor = [System.Drawing.Color]::FromArgb(66, 42, 48)
        if ($triangle.Material -eq "Magma") {
            $baseColor = [System.Drawing.Color]::FromArgb(255, 91, 8)
            $brightness = [Math]::Max($brightness, 0.78)
        }
        elseif ($triangle.Material -eq "Horn") {
            $baseColor = [System.Drawing.Color]::FromArgb(211, 182, 145)
        }
        elseif ($triangle.Material -eq "Crater") {
            $baseColor = [System.Drawing.Color]::FromArgb(102, 31, 18)
        }

        $red = [int]($baseColor.R * $brightness)
        $green = [int]($baseColor.G * $brightness)
        $blue = [int]($baseColor.B * $brightness)
        $faceColor = [System.Drawing.Color]::FromArgb($red, $green, $blue)

        $renderFaces.Add([PSCustomObject]@{
            Depth = $depth / 3.0
            Points = $projectedPoints.ToArray()
            Color = $faceColor
        })
    }

    foreach ($face in ($renderFaces | Sort-Object Depth)) {
        $brush = [System.Drawing.SolidBrush]::new($face.Color)
        $TargetGraphics.FillPolygon($brush, $face.Points)
        $brush.Dispose()
    }

    $labelFont = [System.Drawing.Font]::new(
        "Segoe UI",
        14.0,
        [System.Drawing.FontStyle]::Bold)
    $labelBrush = [System.Drawing.SolidBrush]::new(
        [System.Drawing.Color]::FromArgb(70, 58, 62))
    $labelSize = $TargetGraphics.MeasureString($Label, $labelFont)
    $TargetGraphics.DrawString(
        $Label,
        $labelFont,
        $labelBrush,
        $CenterX - $labelSize.Width / 2.0,
        $LabelY)
    $labelBrush.Dispose()
    $labelFont.Dispose()
}

$previewPath = Join-Path $OutputDirectory "volcanic_boss_preview.png"
$preview = [System.Drawing.Bitmap]::new(1400, 520)
$previewGraphics = [System.Drawing.Graphics]::FromImage($preview)
$previewGraphics.SmoothingMode =
    [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$previewGraphics.Clear([System.Drawing.Color]::FromArgb(242, 238, 235))

try {
    $shadowBrush = [System.Drawing.SolidBrush]::new(
        [System.Drawing.Color]::FromArgb(32, 35, 24, 28))
    $previewGraphics.FillEllipse($shadowBrush, 88, 408, 590, 42)
    $previewGraphics.FillEllipse($shadowBrush, 760, 408, 290, 34)
    $previewGraphics.FillEllipse($shadowBrush, 1082, 408, 255, 34)
    $shadowBrush.Dispose()

    Render-ModelView `
        $previewGraphics `
        380 `
        425 `
        285.0 `
        (-0.55) `
        (-0.22) `
        "THREE-QUARTER" `
        443
    Render-ModelView `
        $previewGraphics `
        870 `
        425 `
        205.0 `
        0.0 `
        0.0 `
        "FRONT (+Z)" `
        443
    Render-ModelView `
        $previewGraphics `
        1200 `
        280 `
        180.0 `
        0.0 `
        ([Math]::PI / 2.0) `
        "TOP" `
        443

    $titleFont = [System.Drawing.Font]::new(
        "Segoe UI",
        22.0,
        [System.Drawing.FontStyle]::Bold)
    $titleBrush = [System.Drawing.SolidBrush]::new(
        [System.Drawing.Color]::FromArgb(55, 39, 44))
    $previewGraphics.DrawString(
        "VOLCANIC CORE BEHEMOTH - OBJ PREVIEW",
        $titleFont,
        $titleBrush,
        36,
        24)
    $titleBrush.Dispose()
    $titleFont.Dispose()

    $preview.Save($previewPath, [System.Drawing.Imaging.ImageFormat]::Png)
}
finally {
    $previewGraphics.Dispose()
    $preview.Dispose()
}

$faceCount = $triangles.Count
Write-Output "Generated $objPath ($faceCount triangles)"
Write-Output "Generated $mtlPath"
Write-Output "Generated $texturePath"
Write-Output "Generated $previewPath"
