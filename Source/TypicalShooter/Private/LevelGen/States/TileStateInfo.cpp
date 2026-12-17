#include "LevelGen/States/TileStateInfo.h"

#include "GameFramework/Actor.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelTileComponents.h"

namespace TileStateInfoImpl
{
	FTileStateInfo Read(const ULevelStateComponent& Component)
	{
		return {true, Component.SupportedStates, Component.Effort};
	}
}

FTileStateInfo TileStates::Describe(const UClass* Prefab)
{
	if (!Prefab || !Prefab->IsChildOf<AActor>())
	{
		return {};
	}
	// LevelTileComponents::ForEach visits native scene components only: this one has no place.
	if (const ULevelStateComponent* Native = Prefab->GetDefaultObject<AActor>()->FindComponentByClass<ULevelStateComponent>())
	{
		return TileStateInfoImpl::Read(*Native);
	}
	FTileStateInfo Info;
	LevelTileComponents::ForEach(Prefab, [&Info](const UActorComponent& Component, const FTransform&)
	{
		if (const ULevelStateComponent* State = Cast<ULevelStateComponent>(&Component))
		{
			Info = TileStateInfoImpl::Read(*State);
		}
	});
	return Info;
}
