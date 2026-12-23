// A two layer arena in the world (LevelGenerationRules A5): its ramp is built, nothing else stands on the ramp.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/LevelRoomTwoLayerArenas.h"

namespace LevelRoomsTwoLayerArenaBuiltTest
{
	ULevelBiome* MakeBiome()
	{
		return LevelBiomeTest::MakeBiome(LevelBiomeTest::MakeSet({{ELevelTileRole::Elevator, TSoftClassPtr<AActor>(TileTestContent::GetPrefab(ELevelTileRole::Elevator))}}));
	}

	/** The first two layer arena of the level and its builder; nullptr if this seed has none. */
	ALevelRoomsBuilder* Build(UWorld& World, const int32 Seed)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		ULevelBiome* Biome = MakeBiome();
		// Two layer arenas from the style (BiomeSettings R10a).
		LevelBiomeTest::GetArenaStyle(*Biome).Height = ELevelRoomHeight::TwoLayer;
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->bGenerateOnBeginPlay = true;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	bool HasRamp(const FLevelRoomLayout& Layout)
	{
		return Layout.Blocks.ContainsByPredicate([](const FLevelBlock& Block) { return !Block.Ramps.IsEmpty(); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsTwoLayerArenaBuiltTest, "TypicalShooter.LevelRooms.TwoLayerArena.Built", LevelRoomsTest::Flags)
bool FLevelRoomsTwoLayerArenaBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsTwoLayerArenaBuiltTest;
	for (int32 Seed = 1; Seed <= 10; ++Seed)
	{
		ShootingTest::FWorldFixture Fixture(true);
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		if (!HasRamp(Layout))
		{
			continue;
		}
		TArray<FLevelCell> TriggerCells;
		for (const AArenaPuzzle* Puzzle : Builder->GetPuzzles())
		{
			for (const AArenaPuzzleTrigger* Trigger : IsValid(Puzzle) ? Puzzle->Triggers : TArray<TObjectPtr<AArenaPuzzleTrigger>>())
			{
				TriggerCells.Add(Builder->GetGeometry().FindCell(Trigger->GetActorLocation()));
			}
		}
		for (const TObjectPtr<ALevelArena>& Arena : Builder->GetArenas())
		{
			const int32 Block = Layout.GetBlockAt(Arena->Cells[0]);
			for (const FLevelRamp& Ramp : Layout.Blocks[Block].Ramps)
			{
				const FVector At = Builder->GetGeometry().GetCellLocation(Ramp.Cell);
				bool bRampPiece = false;
				for (TActorIterator<AActor> It(Fixture.World, TileTestContent::GetPrefab(ELevelTileRole::Elevator)); It; ++It)
				{
					bRampPiece |= FVector::Dist2D(It->GetActorLocation(), At) < 1.0 && FMath::IsNearlyEqual(It->GetActorLocation().Z, At.Z, 1.0);
				}
				TestTrue(TEXT("The ramp is built"), bRampPiece);
				TestFalse(TEXT("No enemies appear on the ramp"), Arena->GetSpawnCells().Contains(Ramp.Cell));
				TestTrue(TEXT("Enemies appear on the terrace too"), Arena->GetSpawnCells().Contains(LevelRooms::GetRampTop(Ramp)));
				for (const FLevelArenaReward& Reward : Arena->Rewards)
				{
					TestFalse(TEXT("No reward on the ramp"), Builder->GetGeometry().FindCell(Reward.GetLocation()) == Ramp.Cell);
				}
				for (const FLevelMechanismSpot& Mechanism : Layout.Mechanisms)
				{
					TestFalse(TEXT("No mechanism on the ramp"), Mechanism.Cell == Ramp.Cell);
				}
				TestFalse(TEXT("No puzzle trigger on the ramp"), TriggerCells.Contains(Ramp.Cell));
			}
		}
		return true;
	}
	AddError(TEXT("No seed of 1..10 has a two layer arena"));
	return true;
}

#endif
