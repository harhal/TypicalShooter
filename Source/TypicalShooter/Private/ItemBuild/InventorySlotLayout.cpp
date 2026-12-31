#include "ItemBuild/InventorySlotLayout.h"

#include "Algo/IsSorted.h"
#include "Content/ProblemText.h"
#include "HhGridFunctions.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "Items/ItemDefinition.h"
#include "Misc/DataValidation.h"

namespace InventorySlotLayoutLocal
{
	const FHhAxialCoord Centre(0, 0);

	/** To lies clockwise on the screen of the direction to From, seen from the centre. */
	bool IsClockwise(const FHhAxialCoord& From, const FHhAxialCoord& To)
	{
		return From.CellCoord.X * To.CellCoord.Y > From.CellCoord.Y * To.CellCoord.X;
	}

	/** Slot A takes Cell rather than slot B. */
	bool IsBetter(const FHhAxialCoord& A, const FHhAxialCoord& B, const FHhAxialCoord& Cell)
	{
		const int32 DistanceA = UHhGridFunctions::GetHexDistance(A, Cell);
		const int32 DistanceB = UHhGridFunctions::GetHexDistance(B, Cell);
		if (DistanceA != DistanceB)
		{
			return DistanceA < DistanceB;
		}
		const int32 OffCentreA = UHhGridFunctions::GetHexDistance(A, Centre);
		const int32 OffCentreB = UHhGridFunctions::GetHexDistance(B, Centre);
		return OffCentreA != OffCentreB ? OffCentreA < OffCentreB : IsClockwise(B, A);
	}
}

FItemSupply FInventorySlotSupply::Get(const int32 Level) const
{
	return { Property, Levels.IsEmpty() ? 0.f : Levels[FMath::Clamp(Level, 0, GetMaxLevel())] };
}

const FInventorySlot* UInventorySlotLayout::FindSlot(const FHhAxialCoord& Location) const
{
	return Slots.FindByPredicate([&Location](const FInventorySlot& Slot) { return Slot.Location == Location; });
}

int32 UInventorySlotLayout::GetArea(const FHhAxialCoord& Location) const
{
	using namespace InventorySlotLayoutLocal;
	if (UHhGridFunctions::GetHexDistance(Location, Centre) > Radius)
	{
		return INDEX_NONE;
	}
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Best == INDEX_NONE || IsBetter(Slots[Index].Location, Slots[Best].Location, Location))
		{
			Best = Index;
		}
	}
	return Best;
}

TArray<int32> UInventorySlotLayout::GetStartingAreas() const
{
	TArray<int32> Areas;
	for (int32 Area = 0; Area < Slots.Num(); ++Area)
	{
		if (Slots[Area].bOpenAtStart)
		{
			Areas.Add(Area);
		}
	}
	return Areas;
}

FGameplayTagContainer UInventorySlotLayout::GetClosedRoles(const TConstArrayView<int32> OpenAreas) const
{
	FGameplayTagContainer Open;
	FGameplayTagContainer Closed;
	for (int32 Area = 0; Area < Slots.Num(); ++Area)
	{
		(OpenAreas.Contains(Area) ? Open : Closed).AddTag(Slots[Area].Role);
	}
	Closed.RemoveTags(Open);
	return Closed;
}

#if WITH_EDITOR
EDataValidationResult UInventorySlotLayout::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	const auto AddProblem = [&Context](const FString& Problem) { Context.AddError(FText::FromString(Problem)); };
	if (Slots.IsEmpty())
	{
		AddProblem(PROBLEM_TEXT(TEXT("The layout has no slots")));
	}
	else if (GetStartingAreas().IsEmpty())
	{
		AddProblem(PROBLEM_TEXT(TEXT("No area is open at the start")));
	}
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FInventorySlot& Slot = Slots[Index];
		if (!Slot.Role.IsValid())
		{
			AddProblem(PROBLEM_TEXT(TEXT("Slot %d has no role"), Index));
		}
		if (GetArea(Slot.Location) == INDEX_NONE)
		{
			AddProblem(PROBLEM_TEXT(TEXT("Slot %d is outside the inventory"), Index));
		}
		if (FindSlot(Slot.Location) != &Slot)
		{
			AddProblem(PROBLEM_TEXT(TEXT("Slot %d is in the cell of another slot"), Index));
		}
		const FItemBuild_ItemFragment* BuiltIn = Slot.BuiltInItem ? Slot.BuiltInItem->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
		if (Slot.BuiltInItem && (!BuiltIn || !BuiltIn->HasRole(Slot.Role)))
		{
			AddProblem(PROBLEM_TEXT(TEXT("Slot %d: its built-in item has not the role of the slot"), Index));
		}
		if (Slot.Supply.Property.IsValid() == Slot.Supply.Levels.IsEmpty() || !Algo::IsSorted(Slot.Supply.Levels))
		{
			AddProblem(PROBLEM_TEXT(TEXT("Slot %d: its supply needs a property and levels that do not fall"), Index));
		}
	}
	return CombineDataValidationResults(Super::IsDataValid(Context),
		Context.GetNumErrors() > ErrorsBefore ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
