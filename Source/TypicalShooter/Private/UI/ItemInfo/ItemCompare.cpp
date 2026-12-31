#include "UI/ItemInfo/ItemCompare.h"

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "InventoryMove.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "UI/ItemGrid/ItemGridFeed.h"
#include "UI/ItemInfo/ItemInfoSettings.h"

namespace ItemCompare
{
	namespace Private
	{
		/** The number as the panel writes it; nothing works in the slot or the base has no such property: a dash. */
		FText Write(const FItemPropertyInfo& Info, const float* Value)
		{
			return Value ? Info.Format(*Value) : UItemInfoSettings::Get().NoValueText;
		}

		const float* FindValue(const FItemSlotBuild& Build, const FGameplayTag& Property)
		{
			const FItemBuildValues* Values = Build.GetValues();
			return Values ? Values->Properties.Find(Property) : nullptr;
		}

		FText WriteName(const FItemSlotBuild& Build)
		{
			const UInventoryItem* Base = Build.GetBase();
			return Base ? Base->GetItemName() : UItemInfoSettings::Get().NoValueText;
		}

		FItemCompareBase CompareSlot(const FItemSlotBuild& Before, const FItemSlotBuild& After)
		{
			const FText& Format = UItemInfoSettings::Get().ChangedNumberFormat;
			const bool bSameBase = Before.GetBase() == After.GetBase();
			FItemCompareBase Result;
			Result.Name = bSameBase ? WriteName(Before) : FText::Format(Format, WriteName(Before), WriteName(After));
			for (const FItemPropertyInfo& Info : GetDefault<UItemBuildSettings>()->Properties)
			{
				const float* Old = FindValue(Before, Info.Property);
				const float* New = FindValue(After, Info.Property);
				const bool bBothNothing = (!Old || *Old == 0.f) && (!New || *New == 0.f);
				const FText OldText = Write(Info, Old);
				const FText NewText = Write(Info, New);
				if (!bBothNothing && (bSameBase || !Info.bMinor) && !OldText.EqualTo(NewText))
				{
					Result.Rows.Add({ Info.Name, FText::Format(Format, OldText, NewText) });
				}
			}
			return Result;
		}
	}

	TArray<FItemCompareBase> Compare(const TConstArrayView<FItemSlotBuild> Before, const TConstArrayView<FItemSlotBuild> After)
	{
		TArray<FItemCompareBase> Changed;
		for (int32 Slot = 0; Slot < Before.Num() && Slot < After.Num(); ++Slot)
		{
			FItemCompareBase Compared = Private::CompareSlot(Before[Slot], After[Slot]);
			if (!Compared.Rows.IsEmpty())
			{
				Changed.Add(MoveTemp(Compared));
			}
		}
		return Changed;
	}

	TArray<FItemCompareBase> Preview(const FInventoryMove& Move)
	{
		TArray<const UInventoryComponent*> Inventories = { Move.Source };
		Inventories.AddUnique(Move.Target);
		TArray<FItemCompareBase> Changed;
		for (const UInventoryComponent* Inventory : Inventories)
		{
			if (const UItemBuildComponent* Builds = FItemGridFeed::FindBuilds(*Inventory))
			{
				Changed.Append(Compare(Builds->GetSlotBuilds(), Builds->Preview(Move.GetLayoutAfter(*Inventory))));
			}
		}
		return Changed;
	}
}
