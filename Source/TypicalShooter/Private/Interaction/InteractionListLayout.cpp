#include "Interaction/InteractionListLayout.h"

TArray<InteractionListLayout::FSlot> InteractionListLayout::Build(const FParams& Params, const int32 NumItems, const int32 SelectedIndex)
{
	TArray<FSlot> Slots;
	const int32 NumSlots = FMath::Max(Params.VisibleSlots, 0);
	Slots.SetNum(NumSlots);
	if (NumSlots == 0 || SelectedIndex < 0 || SelectedIndex >= NumItems)
	{
		return Slots;
	}

	const int32 SelectedSlot = FMath::Clamp(Params.SelectedSlot, 0, NumSlots - 1);
	for (int32 SlotIndex = 0; SlotIndex < NumSlots; ++SlotIndex)
	{
		const int32 ItemIndex = SelectedIndex + SlotIndex - SelectedSlot;
		if (ItemIndex < 0 || ItemIndex >= NumItems)
		{
			continue;
		}

		FSlot& Slot = Slots[SlotIndex];
		Slot.ItemIndex = ItemIndex;
		Slot.bSelected = SlotIndex == SelectedSlot;
		const bool bEdge = SlotIndex == 0 || SlotIndex == NumSlots - 1;
		Slot.Opacity = bEdge && !Slot.bSelected ? Params.EdgeSlotOpacity : 1.f;
	}
	return Slots;
}
