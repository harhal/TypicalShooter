# Generates the HUD style's pixel textures (Docs/Features/HudStyle.md) as PNGs next to this script.
# Colours are greyscale: the brushes tint them with the HUD style palette, so the palette stays in UHudStyleSettings.
# Run:  powershell -File SourceArt/UI/Generate-HudTextures.ps1   then   UnrealEditor-Cmd <uproject> -run=ImportHudAssets
Add-Type -AssemblyName System.Drawing

function New-PixelImage([int]$Width, [int]$Height, [scriptblock]$PixelAt) {
    $Bitmap = New-Object System.Drawing.Bitmap $Width, $Height, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    for ($Y = 0; $Y -lt $Height; $Y++) {
        for ($X = 0; $X -lt $Width; $X++) {
            $Bitmap.SetPixel($X, $Y, (& $PixelAt $X $Y))
        }
    }
    return $Bitmap
}

function Save-Png($Bitmap, [string]$Name) {
    $Path = Join-Path $PSScriptRoot $Name
    $Bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    $Bitmap.Dispose()
    Write-Output "wrote $Path"
}

$Clear = [System.Drawing.Color]::FromArgb(0, 0, 0, 0)
$White = [System.Drawing.Color]::FromArgb(255, 255, 255, 255)
$Black = [System.Drawing.Color]::FromArgb(255, 0, 0, 0)
# sRGB 118 = linear ~0.18: tinted with Frame it lands near the Panel colour.
$Fill = [System.Drawing.Color]::FromArgb(235, 118, 118, 118)

# T_UI_Frame: 12x12 9-slice (margin 4 px) - 2 px border with notched corners, 1 px dark inner line, translucent fill.
$Frame = New-PixelImage 12 12 {
    param($X, $Y)
    $Edge = [Math]::Min([Math]::Min($X, 11 - $X), [Math]::Min($Y, 11 - $Y))
    $Corner = ($X -eq 0 -or $X -eq 11) -and ($Y -eq 0 -or $Y -eq 11)
    if ($Corner) { return $Clear }
    if ($Edge -lt 2) { return $White }
    if ($Edge -eq 2) { return $Black }
    return $Fill
}
Save-Png $Frame "T_UI_Frame.png"

# T_UI_CellSeal: 28x32 pointy-top hex "seal" for inventory cells - 1 px outline, 2x2 contact pads inside the corners,
# a small hollow diamond in the middle (circuit board / occult seal), transparent inside.
$Sqrt3 = [Math]::Sqrt(3)
function Test-InHex([double]$Dx, [double]$Dy, [double]$Radius) {
    $Ax = [Math]::Abs($Dx); $Ay = [Math]::Abs($Dy)
    return ($Ax -le $Sqrt3 / 2 * $Radius) -and ($Ay -le $Radius - $Ax / $Sqrt3)
}
$CellR = 15.5; $Cx = 13.5; $Cy = 15.5
$Vertices = @(0..5 | ForEach-Object {
    $Angle = [Math]::PI / 180 * (60 * $_ - 90)
    , @([Math]::Round($Cx + $CellR * [Math]::Cos($Angle) * 0.72), [Math]::Round($Cy + $CellR * [Math]::Sin($Angle) * 0.72))
})
$Seal = New-PixelImage 28 32 {
    param($X, $Y)
    $Dx = $X - $Cx; $Dy = $Y - $Cy
    foreach ($V in $Vertices) {
        if ($X -ge $V[0] - 1 -and $X -le $V[0] -and $Y -ge $V[1] - 1 -and $Y -le $V[1]) { return $White }
    }
    if ((Test-InHex $Dx $Dy $CellR) -and -not (Test-InHex $Dx $Dy ($CellR - 1.3))) { return $White }
    $Diamond = [Math]::Abs($Dx) + [Math]::Abs($Dy)
    if ($Diamond -ge 2 -and $Diamond -le 3) { return $White }
    return $Clear
}
Save-Png $Seal "T_UI_CellSeal.png"
