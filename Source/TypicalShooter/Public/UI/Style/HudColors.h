// State-dependent colours of HUD elements, picked from the HUD style palette.

#pragma once

#include "CoreMinimal.h"

/** Inventory grid cells: background and the highlight fills (drop target > selected > cursor > hover). */
struct FHudGridColors
{
	FLinearColor Cell;
	/** Faint fill of a cell that can hold an item (locked ones have none). */
	FLinearColor Open;
	FLinearColor Hovered;
	FLinearColor Selected;
	FLinearColor DropTarget;
	FLinearColor Cursor;
	/** Where a carried item works. */
	FLinearColor Fits;
};

namespace HudColors
{
	/** Cell = Frame, hover = faint Text, selected / drop target = Interactive (drop target stronger), cursor = Player. */
	TYPICALSHOOTER_API FHudGridColors ForGrid();

	/** Player colour; danger at or below UHudStyleSettings::LowHealthFraction of Max; dim without a max. */
	TYPICALSHOOTER_API FLinearColor ForHealth(float Health, float Max);

	/** Effect step of an item in the info panel: reached = player colour (active, like powered links), else dim. */
	TYPICALSHOOTER_API FLinearColor ForPowerStep(bool bReached);

	/** A receiver's curse: a threat - danger colour. */
	TYPICALSHOOTER_API FLinearColor ForCurse();

	/** Name of an interaction target row: interactive when selected, plain text otherwise. */
	TYPICALSHOOTER_API FLinearColor ForInteractionRow(bool bSelected);

	/** Heat bar of a weapon or the shield: player colour, danger while jammed. */
	TYPICALSHOOTER_API FLinearColor ForSlotHeat(bool bJammed);

	/** Mark of the overheat's window: interactive, bright text while a press hits it. */
	TYPICALSHOOTER_API FLinearColor ForOverheatMark(bool bOpen);
}
