#include "Items/GameItemSettings.h"

#include "Items/ItemDefinition.h"
#include "Shop/JunkItems.h"
#include "TypicalShooter.h"

FInventoryItemManifest GameItems::Make(const TSoftObjectPtr<UItemDefinition>& Definition)
{
	const UItemDefinition* Asset = Definition.LoadSynchronous();
	UE_CLOG(!Asset, LogTypicalShooter, Error, TEXT("GameItems: no item definition '%s' (Project Settings -> Game -> Game Items)"),
		*Definition.ToString());
	return Asset ? Asset->Manifest : FInventoryItemManifest();
}

FInventoryItemManifest GameItems::MakeBattery()
{
	return Make(GetDefault<UGameItemSettings>()->Battery);
}

FInventoryItemManifest GameItems::MakeSoul()
{
	return Make(GetDefault<UGameItemSettings>()->Soul);
}

namespace GameItemsImpl
{
	static const FJunk_ItemFragment* FindJunk(const FJunkEntry& Entry)
	{
		const UItemDefinition* Asset = Entry.Item.LoadSynchronous();
		return Asset ? Asset->Manifest.GetFragmentOfType<FJunk_ItemFragment>() : nullptr;
	}
}

FInventoryItemManifest GameItems::MakeJunk(const EJunkKind Kind)
{
	for (const FJunkEntry& Entry : GetDefault<UGameItemSettings>()->Junk)
	{
		const FJunk_ItemFragment* Junk = GameItemsImpl::FindJunk(Entry);
		if (Junk && Junk->Kind == Kind)
		{
			return Make(Entry.Item);
		}
	}
	UE_LOG(LogTypicalShooter, Error, TEXT("GameItems: no junk of kind %d (Project Settings -> Game -> Game Items)"), static_cast<int32>(Kind));
	return FInventoryItemManifest();
}

TArray<FJunkKindOdds> GameItems::GetJunkOdds()
{
	TArray<FJunkKindOdds> Odds;
	for (const FJunkEntry& Entry : GetDefault<UGameItemSettings>()->Junk)
	{
		if (const FJunk_ItemFragment* Junk = GameItemsImpl::FindJunk(Entry))
		{
			Odds.Add({Junk->Kind, Entry.Weight, Entry.bRare});
		}
	}
	return Odds;
}

FInventoryItemManifest GameItems::PickJunk(FRandomStream& Random)
{
	const TArray<FJunkKindOdds> Odds = GetJunkOdds();
	const int32 Index = JunkItems::PickIndex(Odds, Random, [](const FJunkKindOdds&) { return true; });
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("GameItems: no junk with a weight (Project Settings -> Game -> Game Items)"));
		return FInventoryItemManifest();
	}
	return MakeJunk(Odds[Index].Kind);
}
