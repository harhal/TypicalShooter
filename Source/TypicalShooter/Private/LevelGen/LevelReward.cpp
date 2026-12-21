#include "LevelGen/LevelReward.h"

#include "Engine/World.h"
#include "ItemsContainer.h"

TSoftClassPtr<AItemsContainer> LevelRewards::GetDefaultContainerClass()
{
	return TSoftClassPtr<AItemsContainer>(FSoftObjectPath(TEXT("/Game/Items/Blueprints/Common/Common/Common/BP_ItemsContainer.BP_ItemsContainer_C")));
}

AItemsContainer* LevelRewards::SpawnContainer(AActor& Owner, const TSoftClassPtr<AItemsContainer>& Class, const FTransform& Transform,
	const FLevelRewardSettings& Settings)
{
	UClass* ContainerClass = Class.LoadSynchronous();
	UWorld* World = Owner.GetWorld();
	if (!ContainerClass || !World || !Owner.HasAuthority())
	{
		return nullptr;
	}
	AItemsContainer* Container = World->SpawnActorDeferred<AItemsContainer>(ContainerClass, Transform, &Owner);
	Container->LootTable = Settings.LootTable;
	Container->LootLevel = Settings.Level;
	Container->LootSeed = Settings.Seed;
	Container->LootRarity = Settings.Rarity;
	Container->DisplayName = Settings.DisplayName;
	Container->FinishSpawning(Transform);
	return Container;
}
