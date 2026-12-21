// Rewards stand at the reward points of their room's tiles (LevelGenerationRules B4a, B7): a core's, else a reward point
// tile on the reward's cell, a bonus elevator's is given out by its exit; without points no reward (BiomeSettings R17).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "EngineUtils.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace LevelCoresRewardPointsTest
{
	ALevelRoomsBuilder* Build(UWorld& World, ULevelBiome* Biome)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	bool HasArenaReward(const ALevelRoomsBuilder& Builder, const FVector& Location)
	{
		TArray<TObjectPtr<ALevelArena>> Arenas = Builder.GetArenas();
		Arenas.Append(Builder.GetBlockArenas());
		return Arenas.ContainsByPredicate([&Location](const ALevelArena* Arena)
		{
			return Arena->Rewards.ContainsByPredicate([&Location](const FLevelArenaReward& Reward) { return Reward.GetLocation().Equals(Location, 1.0); });
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresRewardPointsTest, "TypicalShooter.LevelCores.RewardPoints", RunBuildTest::Flags)
bool FLevelCoresRewardPointsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresRewardPointsTest;
	{
		ShootingTest::FWorldFixture Fixture(true);
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		for (const ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
		{
			LevelBiomeTest::RemoveTiles(*Style, ELevelTileRole::RewardPoint);
		}
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, Biome);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
		{
			TestNull(TEXT("No tiles: no reward point"), Builder->GetRewardPoint(Index));
			TestTrue(TEXT("No points: the cell's centre"), Builder->GetRewardLocation(Index).Equals(Builder->GetGeometry().GetCellLocation(Layout.Rewards[Index].Cell), 1.0));
		}
	}
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTileSet* Tiles = NewObject<ULevelTileSet>(Biome);
	ULevelTile* Podium = NewObject<ULevelTile>(Tiles);
	Podium->Role = ELevelTileRole::RewardPoint;
	Podium->Prefab = ALevelGreyRewardPodium::StaticClass();
	// A safe in the reward rooms: a one cell core with a reward point.
	ULevelCoreTile* Safe = NewObject<ULevelCoreTile>(Tiles);
	Safe->Prefab = ALevelGreyRewardPodium::StaticClass();
	Safe->bAllowsDoorCells = true;
	Tiles->AddTile(Podium);
	LevelBiomeTest::UseTileSet(*Biome, Tiles);
	LevelBiomeTest::AddToStyle(*Biome->Rooms.RewardRoomStyle, Safe);
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, Biome);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FVector Lift(0.0, 0.0, ALevelGreyRewardPodium::Height);
	int32 OnCores = 0;
	int32 OnTiles = 0;
	for (int32 Index = 0; Index < Layout.Rewards.Num(); ++Index)
	{
		const FLevelRewardSpot& Reward = Layout.Rewards[Index];
		const FVector Location = Builder->GetRewardLocation(Index);
		const FString What = FString::Printf(TEXT("Reward %d at %s"), Index, *Location.ToCompactString());
		if (Reward.Kind == ELevelRewardKind::Elevator)
		{
			continue;
		}
		const int32 Block = Layout.GetBlockAt(Reward.Cell);
		const FLevelCorePlacement* Core = Builder->GetCorePlacements().FindByPredicate([Block](const FLevelCorePlacement& Placement) { return Placement.Block == Block; });
		if (Core)
		{
			TestTrue(What + TEXT(": at its room's core point"), Location.Equals(Builder->GetGeometry().GetCellLocation(Core->Anchor) + Lift, 1.0));
			++OnCores;
		}
		else
		{
			TestTrue(What + TEXT(": on the podium on its cell ") + (Builder->GetGeometry().GetCellLocation(Reward.Cell) + Lift).ToCompactString(), Location.Equals(Builder->GetGeometry().GetCellLocation(Reward.Cell) + Lift, 1.0));
			++OnTiles;
		}
		if (Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::RewardRoom)
		{
			TestTrue(What + TEXT(": its arena puts the container there"), HasArenaReward(*Builder, Location));
		}
	}
	TestTrue(TEXT("Some rewards stand on cores, some on podiums"), OnCores > 0 && OnTiles > 0);
	int32 Podiums = 0;
	for (TActorIterator<ALevelGreyRewardPodium> It(Fixture.World); It; ++It)
	{
		++Podiums;
	}
	TestEqual(TEXT("A podium per core and per reward cell outside the cores' rooms"),
		Podiums, Builder->GetCorePlacements().Num() + Builder->GetRewardTileCells().Num());
	return true;
}

#endif
