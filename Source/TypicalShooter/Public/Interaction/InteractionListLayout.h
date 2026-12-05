#pragma once

#include "CoreMinimal.h"

/**
 * Layout of the interaction list "drum" (Docs/Features/Interaction.md, R6 / R6a): a fixed number of slots, the selected
 * item always in SelectedSlot, neighbours above / below it, slots past the ends of the list empty, items in the edge
 * slots translucent.
 */
namespace InteractionListLayout
{
	struct FParams
	{
		int32 VisibleSlots = 5;
		/** Slot of the selected item (clamped to the slots). */
		int32 SelectedSlot = 2;
		/** Opacity of an item in the top / bottom slot (the selected item is never faded). */
		float EdgeSlotOpacity = 0.4f;
	};

	struct FSlot
	{
		/** Index into the list, INDEX_NONE = empty slot. */
		int32 ItemIndex = INDEX_NONE;
		float Opacity = 1.f;
		bool bSelected = false;

		bool IsEmpty() const { return ItemIndex == INDEX_NONE; }
	};

	/** One entry per slot, top to bottom. SelectedIndex INDEX_NONE (empty list) = all slots empty. */
	TYPICALSHOOTER_API TArray<FSlot> Build(const FParams& Params, int32 NumItems, int32 SelectedIndex);
}
