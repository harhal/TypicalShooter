#include "Items/GameItemSettings.h"

#include "Items/ItemDefinition.h"
#include "Items/JunkKinds.h"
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

FInventoryItemManifest GameItems::MakeJunk(const FGameplayTag& Kind)
{
	const FJunkEntry* Entry = GetDefault<UGameItemSettings>()->Junk.FindByPredicate([&Kind](const FJunkEntry& Each) { return Each.Kind == Kind; });
	UE_CLOG(!Entry, LogTypicalShooter, Error, TEXT("GameItems: no junk of kind '%s' (Project Settings -> Game -> Game Items)"), *Kind.ToString());
	return Entry ? Make(Entry->Item) : FInventoryItemManifest();
}

TArray<FJunkKindOdds> GameItems::GetJunkOdds()
{
	TArray<FJunkKindOdds> Odds;
	for (const FJunkEntry& Entry : GetDefault<UGameItemSettings>()->Junk)
	{
		Odds.Add({Entry.Kind, Entry.Weight, Entry.bRare});
	}
	return Odds;
}

FInventoryItemManifest GameItems::PickJunk(FRandomStream& Random)
{
	const TArray<FJunkKindOdds> Odds = GetJunkOdds();
	const int32 Index = JunkKinds::PickIndex(Odds, Random, [](const FJunkKindOdds&) { return true; });
	if (Index == INDEX_NONE)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("GameItems: no junk with a weight (Project Settings -> Game -> Game Items)"));
		return FInventoryItemManifest();
	}
	return MakeJunk(Odds[Index].Kind);
}
