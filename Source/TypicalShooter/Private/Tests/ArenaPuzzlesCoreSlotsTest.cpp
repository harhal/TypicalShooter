// A room core's trigger slots take puzzle triggers like decor, pillars and wall niches (LevelGenerationRules B8).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"
#include "ArenaPuzzlesTestSlotCore.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesCoreSlotsTest, "TypicalShooter.ArenaPuzzles.CoreSlots", RunBuildTest::Flags)
bool FArenaPuzzlesCoreSlotsTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Biome = RunBuildTest::MakeBiome();
	ULevelTileSet* Set = NewObject<ULevelTileSet>(Biome);
	ULevelCoreTile* Core = NewObject<ULevelCoreTile>(Set);
	Core->Prefab = AArenaPuzzlesTestSlotCore::StaticClass();
	Core->RoomKinds = {ELevelRoomKind::BigArena, ELevelRoomKind::SmallArena};
	Core->bAllowsDoorCells = true;
	Set->Tiles.Add(Core);
	Biome->Rooms.TileSet = Set;
	ALevelRoomsBuilder* Builder = Fixture.World->SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = Biome;
	Builder->bGenerateOnBeginPlay = false;
	Builder->Rooms = LevelRoomsTest::MakeParams();
	Builder->Rooms.Cores = FLevelCoreChances::All(1.f);
	Builder->Rooms.Cover.PillarWeight = 0.f;
	Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
	Builder->Rooms.RewardRoomCount = Builder->Rooms.BonusElevatorCount = {0, 0};
	Builder->Rooms.Puzzles.UpgradedReward.Kinds = {{EArenaPuzzleKind::HitTarget, 1.f}};
	Builder->Rooms.Puzzles.UpgradedReward.WaveChance = Builder->Rooms.Puzzles.UpgradedReward.BossChance = 0.f;
	Builder->FinishSpawning(FTransform::Identity);

	const FTransform Slot = LevelTriggerSlots::Collect(AArenaPuzzlesTestSlotCore::StaticClass())[0].Transform;
	int32 OnCores = 0;
	for (int32 Seed = 1; Seed <= 3; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
			const bool bCored = Builder->GetCorePlacements().ContainsByPredicate([&Spot](const FLevelCorePlacement& Placement) { return Placement.Block == Spot.Block; });
			const AArenaPuzzle* Puzzle = Builder->GetPuzzles()[Index];
			const FString What = FString::Printf(TEXT("Seed %d puzzle %d"), Seed, Index);
			TestEqual(What + TEXT(": a puzzle only where a core brings a slot"), IsValid(Puzzle), bCored);
			if (!IsValid(Puzzle))
			{
				continue;
			}
			TestEqual(What + TEXT(": one target"), Puzzle->Triggers.Num(), 1);
			for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
			{
				const bool bAtCore = Builder->GetCorePlacements().ContainsByPredicate([&](const FLevelCorePlacement& Placement)
				{
					return Placement.Block == Spot.Block
						&& (Slot * Builder->GetCoreTransform(Placement)).GetLocation().Equals(Trigger->GetActorLocation(), 0.5);
				});
				TestTrue(What + TEXT(": the trigger stands in the core's slot"), bAtCore);
				OnCores += bAtCore ? 1 : 0;
			}
		}
	}
	TestTrue(TEXT("Some triggers in core slots"), OnCores > 0);
	return true;
}

#endif
