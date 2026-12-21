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

FInventoryItemManifest GameItems::MakeJunk(const EJunkKind Kind)
{
	for (const TSoftObjectPtr<UItemDefinition>& Definition : GetDefault<UGameItemSettings>()->Junk)
	{
		const UItemDefinition* Asset = Definition.LoadSynchronous();
		const FJunk_ItemFragment* Junk = Asset ? Asset->Manifest.GetFragmentOfType<FJunk_ItemFragment>() : nullptr;
		if (Junk && Junk->Kind == Kind)
		{
			return Asset->Manifest;
		}
	}
	UE_LOG(LogTypicalShooter, Error, TEXT("GameItems: no junk of kind %d (Project Settings -> Game -> Game Items)"), static_cast<int32>(Kind));
	return FInventoryItemManifest();
}

FInventoryItemManifest GameItems::PickJunk(FRandomStream& Random)
{
	const TArray<TSoftObjectPtr<UItemDefinition>>& Junk = GetDefault<UGameItemSettings>()->Junk;
	const int32 Index = Random.RandRange(0, Junk.Num() - 1);
	return Junk.IsValidIndex(Index) ? Make(Junk[Index]) : Make(TSoftObjectPtr<UItemDefinition>());
}
