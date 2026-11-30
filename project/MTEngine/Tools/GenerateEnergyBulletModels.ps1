param(
    [string]$OutputDirectory = "Assets/Resources/projectile"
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

function New-FacetTexture {
    param(
        [string]$Path,
        [System.Drawing.Color[]]$Colors
    )

    $size = 256
    $bitmap = [System.Drawing.Bitmap]::new($size, $size)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)

    try {
        $halfSize = $size / 2
        for ($index = 0; $index -lt 4; $index++) {
            $x = ($index % 2) * $halfSize
            $y = [Math]::Floor($index / 2) * $halfSize
            $brush = [System.Drawing.SolidBrush]::new($Colors[$index])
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

function Write-EnergyBulletObj {
    param(
        [string]$Path,
        [string]$ObjectName,
        [string]$MaterialFile
    )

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

    for ($index = 0; $index -lt $vertices.Count; $index++) {
        $vertices[$index] = Get-NormalizedPoint $vertices[$index]
    }

    $faces = @(
        @(0, 11, 5), @(0, 5, 1), @(0, 1, 7), @(0, 7, 10), @(0, 10, 11),
        @(1, 5, 9), @(5, 11, 4), @(11, 10, 2), @(10, 7, 6), @(7, 1, 8),
        @(3, 9, 4), @(3, 4, 2), @(3, 2, 6), @(3, 6, 8), @(3, 8, 9),
        @(4, 9, 5), @(2, 4, 11), @(6, 2, 10), @(8, 6, 7), @(9, 8, 1)
    )

    $lines = [System.Collections.Generic.List[string]]::new()
    $lines.Add("# Bright 20-face low-poly energy bullet")
    $lines.Add("mtllib $MaterialFile")
    $lines.Add("o $ObjectName")

    foreach ($vertex in $vertices) {
        $lines.Add((
            "v {0:F6} {1:F6} {2:F6}" -f
            $vertex.X,
            $vertex.Y,
            $vertex.Z))
    }

    # Centers of the four texture quadrants. Every triangle samples one
    # bright color, keeping the facets distinct without adding materials.
    $lines.Add("vt 0.250000 0.250000")
    $lines.Add("vt 0.750000 0.250000")
    $lines.Add("vt 0.250000 0.750000")
    $lines.Add("vt 0.750000 0.750000")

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

    $lines.Add("usemtl Energy")
    $lines.Add("s off")

    for ($faceIndex = 0; $faceIndex -lt $faces.Count; $faceIndex++) {
        $face = $faces[$faceIndex]
        $textureIndex = ($faceIndex % 4) + 1
        $normalIndex = $faceIndex + 1
        $vertexOne = $face[0] + 1
        $vertexTwo = $face[1] + 1
        $vertexThree = $face[2] + 1
        $lines.Add(
            "f $vertexOne/$textureIndex/$normalIndex " +
            "$vertexTwo/$textureIndex/$normalIndex " +
            "$vertexThree/$textureIndex/$normalIndex")
    }

    [System.IO.File]::WriteAllLines($Path, $lines)
}

function Write-EnergyBulletMaterial {
    param(
        [string]$Path,
        [string]$TextureFile
    )

    $content = @"
# Bright low-poly energy material
newmtl Energy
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

$playerColors = @(
    [System.Drawing.Color]::FromArgb(255, 89, 245, 255),
    [System.Drawing.Color]::FromArgb(255, 37, 225, 242),
    [System.Drawing.Color]::FromArgb(255, 134, 250, 255),
    [System.Drawing.Color]::FromArgb(255, 24, 207, 230)
)
$bossColors = @(
    [System.Drawing.Color]::FromArgb(255, 255, 157, 38),
    [System.Drawing.Color]::FromArgb(255, 255, 119, 13),
    [System.Drawing.Color]::FromArgb(255, 255, 193, 76),
    [System.Drawing.Color]::FromArgb(255, 244, 95, 5)
)

New-FacetTexture `
    (Join-Path $OutputDirectory "player_energy_bullet.png") `
    $playerColors
New-FacetTexture `
    (Join-Path $OutputDirectory "boss_energy_bullet.png") `
    $bossColors

Write-EnergyBulletObj `
    (Join-Path $OutputDirectory "player_energy_bullet.obj") `
    "PlayerEnergyBullet" `
    "player_energy_bullet.mtl"
Write-EnergyBulletObj `
    (Join-Path $OutputDirectory "boss_energy_bullet.obj") `
    "BossEnergyBullet" `
    "boss_energy_bullet.mtl"

Write-EnergyBulletMaterial `
    (Join-Path $OutputDirectory "player_energy_bullet.mtl") `
    "player_energy_bullet.png"
Write-EnergyBulletMaterial `
    (Join-Path $OutputDirectory "boss_energy_bullet.mtl") `
    "boss_energy_bullet.png"

Write-Output "Generated energy bullet models in $OutputDirectory"
