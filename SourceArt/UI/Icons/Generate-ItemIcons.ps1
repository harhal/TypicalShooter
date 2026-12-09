# Generates 32x32 pixel-art item icons (Docs/Features/HudStyle.md R6) as PNGs next to this script: simple shapes in the
# art direction palette plus an automatic dark outline. Re-run, then UnrealEditor-Cmd <uproject> -run=ImportHudAssets.
Add-Type -AssemblyName System.Drawing

$Size = 32
$C = @{
    White = '#E6E9EF'; Steel = '#8A93A6'; DarkSteel = '#3A4256'; Red = '#FF3B3B'; Crimson = '#8E1B2E'
    Gold = '#FFC83D'; Brass = '#C99A3B'; Cyan = '#3EE8E0'; Acid = '#7BD43A'; Orange = '#FF8A1F'; Outline = '#0B0D12'
}

function New-Canvas { return ,(New-Object 'string[,]' $Size, $Size) }

function Set-Rect($Canvas, [int]$X0, [int]$Y0, [int]$X1, [int]$Y1, [string]$Color) {
    for ($Y = [Math]::Max(0, $Y0); $Y -le [Math]::Min($Size - 1, $Y1); $Y++) {
        for ($X = [Math]::Max(0, $X0); $X -le [Math]::Min($Size - 1, $X1); $X++) { $Canvas[$X, $Y] = $Color }
    }
}

function Set-Disc($Canvas, [double]$Cx, [double]$Cy, [double]$R, [string]$Color) {
    for ($Y = 0; $Y -lt $Size; $Y++) {
        for ($X = 0; $X -lt $Size; $X++) {
            if ((($X - $Cx) * ($X - $Cx) + ($Y - $Cy) * ($Y - $Cy)) -le $R * $R) { $Canvas[$X, $Y] = $Color }
        }
    }
}

# Shield / spike: a downward triangle from the row Y0 (X0..X1) to the tip at (TipX, TipY).
function Set-Tri($Canvas, [int]$X0, [int]$X1, [int]$Y0, [int]$TipX, [int]$TipY, [string]$Color) {
    for ($Y = $Y0; $Y -le $TipY; $Y++) {
        $T = ($Y - $Y0) / [double]($TipY - $Y0)
        $L = [Math]::Round($X0 + ($TipX - $X0) * $T); $Rr = [Math]::Round($X1 + ($TipX - $X1) * $T)
        Set-Rect $Canvas $L $Y $Rr $Y $Color
    }
}

function Clear-Rect($Canvas, [int]$X0, [int]$Y0, [int]$X1, [int]$Y1) { Set-Rect $Canvas $X0 $Y0 $X1 $Y1 $null }

# Small circuit chip used by the power items: body, gold pins left / right.
function Set-Chip($Canvas) {
    Set-Rect $Canvas 10 11 21 20 $C.DarkSteel
    foreach ($Y in 12, 15, 18) { Set-Rect $Canvas 7 $Y 9 ($Y + 1) $C.Gold; Set-Rect $Canvas 22 $Y 24 ($Y + 1) $C.Gold }
}

function Save-Icon($Canvas, [string]$Name) {
    $Bitmap = New-Object System.Drawing.Bitmap $Size, $Size, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $Outline = [System.Drawing.ColorTranslator]::FromHtml($C.Outline)
    for ($Y = 0; $Y -lt $Size; $Y++) {
        for ($X = 0; $X -lt $Size; $X++) {
            $Pixel = $Canvas[$X, $Y]
            if ($Pixel) {
                $Bitmap.SetPixel($X, $Y, [System.Drawing.ColorTranslator]::FromHtml($Pixel))
                continue
            }
            $Edge = $false
            foreach ($D in @(@(1, 0), @(-1, 0), @(0, 1), @(0, -1))) {
                $Nx = $X + $D[0]; $Ny = $Y + $D[1]
                if ($Nx -ge 0 -and $Ny -ge 0 -and $Nx -lt $Size -and $Ny -lt $Size -and $Canvas[$Nx, $Ny]) { $Edge = $true }
            }
            $Bitmap.SetPixel($X, $Y, $(if ($Edge) { $Outline } else { [System.Drawing.Color]::FromArgb(0, 0, 0, 0) }))
        }
    }
    $Path = Join-Path $PSScriptRoot "T_Icon_$Name.png"
    $Bitmap.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
    $Bitmap.Dispose()
    Write-Output "wrote $Path"
}

# --- Consumables / gear (test items) ---
$I = New-Canvas; Set-Rect $I 12 6 19 9 $C.Steel; Set-Rect $I 5 9 26 25 $C.White
Set-Rect $I 14 11 17 23 $C.Red; Set-Rect $I 9 15 22 18 $C.Red; Save-Icon $I 'Medkit'

$I = New-Canvas
foreach ($X in 7, 14, 21) { Set-Rect $I $X 14 ($X + 3) 26 $C.Brass; Set-Rect $I $X 9 ($X + 3) 13 $C.Gold; Set-Rect $I ($X + 1) 7 ($X + 2) 8 $C.Gold }
Save-Icon $I 'Ammo'

$I = New-Canvas; Set-Disc $I 15.5 18.5 8 $C.Acid; Set-Rect $I 13 18 18 19 $C.DarkSteel
Set-Rect $I 13 7 18 10 $C.Steel; Set-Disc $I 22 7 2.5 $C.Steel; Clear-Rect $I 22 7 22 7; Save-Icon $I 'Grenade'

$I = New-Canvas; Set-Rect $I 8 8 23 25 $C.Steel; Clear-Rect $I 13 8 18 11
Set-Rect $I 5 8 8 13 $C.Steel; Set-Rect $I 23 8 26 13 $C.Steel; Set-Rect $I 15 13 16 23 $C.Cyan; Save-Icon $I 'Armor'

$I = New-Canvas; Set-Rect $I 4 13 25 18 $C.DarkSteel; Set-Rect $I 8 11 10 20 $C.Steel; Set-Rect $I 19 11 21 20 $C.Steel
Set-Rect $I 26 12 27 19 $C.Cyan; Save-Icon $I 'Scope'

# --- Power items: drawn small in the cell centre, over the face spokes ---
$I = New-Canvas; Set-Disc $I 15.5 15.5 10 $C.Crimson; Set-Disc $I 15.5 15.5 6 $C.Orange; Set-Disc $I 15.5 15.5 2.5 $C.Gold
Save-Icon $I 'Core'

$I = New-Canvas; Set-Chip $I; Set-Rect $I 10 15 21 16 $C.Cyan; Save-Icon $I 'ConduitStraight'

$I = New-Canvas; Set-Chip $I; Set-Rect $I 10 15 16 16 $C.Cyan; Set-Rect $I 15 15 16 20 $C.Cyan; Save-Icon $I 'ConduitBent'

$I = New-Canvas; Set-Chip $I; Set-Rect $I 15 15 16 19 $C.Gold
Set-Rect $I 15 12 16 12 $C.Gold; Set-Rect $I 14 13 17 13 $C.Gold; Set-Rect $I 13 14 18 14 $C.Gold
Save-Icon $I 'Amplifier'

$I = New-Canvas; Set-Rect $I 3 14 28 15 $C.Steel; Set-Rect $I 9 13 20 18 $C.DarkSteel; Set-Rect $I 3 15 9 20 $C.Brass
Set-Rect $I 14 19 16 24 $C.DarkSteel; Set-Rect $I 20 12 22 12 $C.Cyan; Save-Icon $I 'RifleReceiver'

$I = New-Canvas; Set-Rect $I 3 12 28 13 $C.Steel; Set-Rect $I 3 14 28 15 $C.Steel; Set-Rect $I 15 16 22 18 $C.Brass
Set-Rect $I 9 12 14 17 $C.DarkSteel; Set-Rect $I 3 14 9 20 $C.Brass; Save-Icon $I 'ShotgunReceiver'

$I = New-Canvas; Set-Disc $I 15.5 18.5 8 $C.Acid; Set-Rect $I 7 17 24 19 $C.Cyan; Set-Rect $I 13 7 18 10 $C.Steel
Save-Icon $I 'GrenadeReceiver'

$I = New-Canvas; Set-Rect $I 8 6 23 16 $C.Cyan; Set-Tri $I 8 23 17 15 27 $C.Cyan
Set-Rect $I 11 9 20 14 $C.White; Set-Tri $I 11 20 15 15 22 $C.White; Save-Icon $I 'ShieldReceiver'

# --- Power sources (Docs/Features/PowerSources.md): converters = a ring core with the sign of their resource ---
function Set-ConverterRing($Canvas, [string]$Ring) {
    Set-Disc $Canvas 15.5 15.5 11 $Ring; Set-Disc $Canvas 15.5 15.5 8 $C.DarkSteel
}

# Flame / drop: an upward triangle from the base row Y1 (X0..X1) up to the tip at (TipX, TipY).
function Set-UpTri($Canvas, [int]$X0, [int]$X1, [int]$Y1, [int]$TipX, [int]$TipY, [string]$Color) {
    for ($Y = $TipY; $Y -le $Y1; $Y++) {
        $T = ($Y - $TipY) / [double]($Y1 - $TipY)
        $L = [Math]::Round($TipX + ($X0 - $TipX) * $T); $Rr = [Math]::Round($TipX + ($X1 - $TipX) * $T)
        Set-Rect $Canvas $L $Y $Rr $Y $Color
    }
}

$I = New-Canvas; Set-ConverterRing $I $C.Crimson
Set-Disc $I 15.5 18.5 4.5 $C.Red; Set-UpTri $I 12 19 17 15 8 $C.Red; Set-Rect $I 14 17 14 18 $C.White
Save-Icon $I 'PainConverter'

$I = New-Canvas; Set-ConverterRing $I $C.Brass
Set-Rect $I 16 8 18 9 $C.Cyan; Set-Rect $I 14 10 16 13 $C.Cyan; Set-Rect $I 12 14 19 15 $C.Cyan
Set-Rect $I 15 16 17 19 $C.Cyan; Set-Rect $I 13 20 15 22 $C.Cyan; Save-Icon $I 'EnergyConverter'

$I = New-Canvas; Set-ConverterRing $I $C.Acid
Set-Disc $I 15.5 17.5 4 $C.White; Set-Tri $I 12 19 14 16 9 $C.White; Set-Rect $I 14 16 14 17 $C.DarkSteel
Set-Rect $I 17 16 17 17 $C.DarkSteel; Save-Icon $I 'SoulConverter'

$I = New-Canvas; Set-Rect $I 13 4 18 6 $C.Gold; Set-Rect $I 9 7 22 27 $C.Steel; Set-Rect $I 11 9 20 25 $C.DarkSteel
foreach ($Y in 10, 15, 20) { Set-Rect $I 12 $Y 19 ($Y + 3) $C.Cyan }
Save-Icon $I 'Battery'

$I = New-Canvas; Set-Disc $I 15.5 20.5 6.5 $C.White; Set-UpTri $I 9 22 19 19 4 $C.White; Set-UpTri $I 10 15 14 9 7 $C.White
Set-Rect $I 13 19 14 21 $C.Cyan; Set-Rect $I 17 19 18 21 $C.Cyan; Save-Icon $I 'Soul'

# Junk (Docs/Features/LevelStructures.md R7): scrap plates, a sulfur lump, a whispering speech bubble.
$I = New-Canvas; Set-Rect $I 6 14 20 24 $C.Steel; Set-Rect $I 12 8 25 17 $C.DarkSteel; Set-Rect $I 13 9 24 16 $C.Steel
Set-Rect $I 8 16 10 18 $C.DarkSteel; Set-Rect $I 16 20 18 22 $C.DarkSteel; Set-Rect $I 21 11 22 12 $C.Brass
Clear-Rect $I 6 23 8 24; Clear-Rect $I 23 8 25 9; Save-Icon $I 'Scrap'

$I = New-Canvas; Set-Disc $I 15.5 18.5 8 $C.Gold; Set-Disc $I 11.5 12.5 4.5 $C.Gold; Set-Disc $I 20.5 13.5 4 $C.Gold
Set-Rect $I 11 11 13 13 $C.White; Set-Rect $I 18 17 20 19 $C.Brass; Set-Rect $I 12 21 14 23 $C.Brass
Set-Rect $I 21 22 22 23 $C.Orange; Save-Icon $I 'Sulfur'

$I = New-Canvas; Set-Rect $I 5 7 26 20 $C.Steel; Set-Rect $I 7 9 24 18 $C.DarkSteel; Set-Tri $I 9 14 21 8 26 $C.Steel
foreach ($X in 10, 15, 20) { Set-Rect $I $X 13 ($X + 1) 14 $C.Red }
Save-Icon $I 'Gossip'
