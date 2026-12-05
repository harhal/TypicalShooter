// State-dependent colours of HUD elements, picked from the HUD style palette.

#pragma once

#include "CoreMinimal.h"

/** Inventory grid cells: background and the highlight fills (drop target > selected > cursor > hover). */
struct FHudGridColors
{
	FLinearColor Cell;
	FLinearColor Hovered;
	FLinearColor Selected;
	FLinearColor DropTarget;
	FLinearColor Cursor;
};

namespace HudColors
{
	/** Cell = Frame, hover = faint Text, selected / drop target = Interactive (drop target stronger), cursor = Player. */
	TYPICALSHOOTER_API FHudGridColors ForGrid();

	/** Player colour; danger at or below UHudStyleSettings::LowHealthFraction of Max; dim without a max. */
	TYPICALSHOOTER_API FLinearColor ForHealth(float Health, float Max);

	/** Name of an interaction target row: interactive when selected, plain text otherwise. */
	TYPICALSHOOTER_API FLinearColor ForInteractionRow(bool bSelected);
}
