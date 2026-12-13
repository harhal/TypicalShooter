#include "LevelGen/Tiles/LevelTilePoints.h"

#include "LevelGen/Tiles/LevelTileComponents.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

FLevelTilePoints LevelTilePoints::Collect(const UClass* Prefab)
{
	FLevelTilePoints Points;
	LevelTileComponents::ForEach(Prefab, [&Points](const UActorComponent& Component, const FTransform& Transform)
	{
		if (Component.IsA<ULevelRewardPointComponent>())
		{
			Points.Rewards.Add(Transform);
		}
		else if (Component.IsA<ULevelSpawnPointComponent>())
		{
			Points.Spawns.Add(Transform);
		}
	});
	return Points;
}
