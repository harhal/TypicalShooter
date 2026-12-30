#include "LevelGen/LevelReward.h"

#include "Engine/World.h"
#include "ItemsContainer.h"

AItemsContainer* LevelRewards::SpawnContainer(AActor& Owner, const FTransform& Transform, const FLevelRewardSettings& Settings)
{
	UClass* ContainerClass = Settings.ContainerClass.LoadSynchronous();
	UWorld* World = Owner.GetWorld();
	if (!ContainerClass || !World || !Owner.HasAuthority())
	{
		return nullptr;
	}
	AItemsContainer* Container = World->SpawnActorDeferred<AItemsContainer>(ContainerClass, Transform, &Owner);
	Container->LootLevel = Settings.Level;
	Container->LootSeed = Settings.Seed;
	Container->LootRarity = Settings.Rarity;
	Container->FinishSpawning(Transform);
	return Container;
}
