// Shortcuts to the HUD style (UHudStyleSettings) for Slate / UMG code.

#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "UI/Style/HudStyleSettings.h"

namespace HudStyle
{
	TYPICALSHOOTER_API const UHudStyleSettings& Get();

	TYPICALSHOOTER_API FLinearColor Color(EHudColor Color);

	/** Font of a role: the style's font family, or the engine default font when it is unset / missing. */
	TYPICALSHOOTER_API FSlateFontInfo Font(EHudFont Role);

	/** Pixel panel frame (9-slice of FrameTexture) tinted with a palette colour; a flat tinted box without the texture. */
	TYPICALSHOOTER_API FSlateBrush FrameBrush(EHudColor Tint);

	/** Framed button: Normal at rest, the interactive colour when hovered / pressed. */
	TYPICALSHOOTER_API FButtonStyle ButtonStyle(EHudColor Normal);

	/** Inventory cell "seal" image (CellTexture, white = tinted by the grid's cell colour); empty without the texture. */
	TYPICALSHOOTER_API FSlateBrush CellBrush();

	/** Free space from the scale of the style. */
	TYPICALSHOOTER_API float Space(EHudSpace Space);

	/** A plain white box, tinted by the caller; lives as long as the program. */
	TYPICALSHOOTER_API const FSlateBrush* WhiteBrush();

	/** Padding that keeps content inside the frame border. */
	TYPICALSHOOTER_API FMargin FramePadding();

	/** The style's palette colour from an sRGB hex string ("3EE8E0"). */
	TYPICALSHOOTER_API FLinearColor FromHex(const TCHAR* Hex);
}
