// Slums point tiles used by room generation: enemy spawn hatch and reward podium.

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"
#include "LevelGen/Tiles/LevelTile.h"

namespace SlumsDecorImpl
{
	using SlumsContent::Part;

	template <typename T>
	UClass* Prefab(const FString& Name, TArray<FLevelKitPart> Parts)
	{
		return LevelGenContent::MakePrefab<T>(TEXT("BP_Slums_") + Name, [&](T& Actor) { Actor.KitParts = MoveTemp(Parts); },
			SlumsContent::PrefabFolder());
	}

	void AddPoints(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		Tiles.Add(MakeTile(TEXT("SpawnHatch"), ELevelTileRole::SpawnPoint, Prefab<ALevelGreySpawnHatch>(TEXT("SpawnHatch"), {
			Part(TEXT("TrafficAsset_03"), FVector(130.0, 130.0, 0.0)), Part(TEXT("TrafficAsset_03"), FVector(-130.0, 130.0, 0.0)),
			Part(TEXT("TrafficAsset_01"), FVector(130.0, -130.0, 0.0))})));
		Tiles.Add(MakeTile(TEXT("RewardPodium"), ELevelTileRole::RewardPoint, Prefab<ALevelGreyRewardPodium>(TEXT("RewardPodium"), {
			Part(TEXT("PaperBox_01"), FVector(0.0, 130.0, 0.0), 80.0), Part(TEXT("PaperBox_03"), FVector(0.0, -130.0, 0.0), 100.0)})));
	}
}

void SlumsContent::AddDecorTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles)
{
	SlumsDecorImpl::AddPoints(Tiles);
}

#endif
