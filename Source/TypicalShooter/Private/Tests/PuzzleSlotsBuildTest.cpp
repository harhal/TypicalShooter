// Puzzle triggers placed by the builder into the tile slots of their arena (PuzzleSlots R7, R8, R9): on slot decor, decor
// swapped for slot decor when short, never at bare walls (LevelGenerationRules B8); the same decor on every build of a seed.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "Engine/TargetPoint.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"

namespace PuzzleSlotsBuildTest
{
	/** Arenas with one decor per cell: plain decor of weight 1, slot decor of SlotWeight (0 = none). */
	ALevelRoomsBuilder* Build(UWorld& World, const float SlotWeight, const int32 Seed)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		auto AddDecor = [Set](UClass* Class, const float Weight)
		{
			ULevelTile* Tile = NewObject<ULevelTile>(Set);
			Tile->Role = ELevelTileRole::Decor;
			Tile->Prefab = Class;
			Tile->Weight = Weight;
			Set->Tiles.Add(Tile);
		};
		AddDecor(ATargetPoint::StaticClass(), 1.f);
		if (SlotWeight > 0.f)
		{
			AddDecor(APuzzleSlotsTestDecor::StaticClass(), SlotWeight);
		}
		ULevelArenaStyle* Style = NewObject<ULevelArenaStyle>();
		Style->TileSet = Set;
		Style->MinDecorPerCell = Style->MaxDecorPerCell = 1;
		Biome->Rooms.BigArenaStyles = Biome->Rooms.SmallArenaStyles = {{Style, 1.f}};

		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms.BigArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.RewardRoomCount = {0, 0};
		Builder->Rooms.BonusElevatorCount = {0, 0};
		FArenaPuzzleChances& Chances = Builder->Rooms.Puzzles.UpgradedReward;
		Chances.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
		Chances.WaveChance = Chances.BossChance = 0.f;
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(Seed);
		return Builder;
	}

	TArray<const AActor*> GetOf(const ALevelRoomsBuilder& Builder, const UClass* Class)
	{
		TArray<const AActor*> Result;
		for (const AActor* Actor : Builder.GetPieces())
		{
			if (Actor && Actor->GetClass() == Class)
			{
				Result.Add(Actor);
			}
		}
		return Result;
	}

	TArray<const AArenaPuzzleTrigger*> GetTriggers(const ALevelRoomsBuilder& Builder)
	{
		TArray<const AArenaPuzzleTrigger*> Result;
		for (const AArenaPuzzle* Puzzle : Builder.GetPuzzles())
		{
			// None where a reward room's wall is destructible instead (LevelGenerationRules A8).
			if (!Puzzle)
			{
				continue;
			}
			for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
			{
				Result.Add(Trigger);
			}
		}
		return Result;
	}

	/** The trigger stands at the slot of one of the slot decor, with its rotation; no slot holds two. */
	int32 CountOnSlots(const ALevelRoomsBuilder& Builder)
	{
		const FTransform Slot = LevelTriggerSlots::Collect(APuzzleSlotsTestDecor::StaticClass())[0].Transform;
		TArray<const AActor*> Free = GetOf(Builder, APuzzleSlotsTestDecor::StaticClass());
		int32 Count = 0;
		for (const AArenaPuzzleTrigger* Trigger : GetTriggers(Builder))
		{
			const int32 Found = Free.IndexOfByPredicate([&](const AActor* Decor)
			{
				const FTransform World = Slot * Decor->GetActorTransform();
				return World.GetLocation().Equals(Trigger->GetActorLocation(), 0.5)
					&& World.GetRotation().Equals(Trigger->GetActorQuat(), 0.001);
			});
			if (Found != INDEX_NONE)
			{
				Free.RemoveAt(Found);
				++Count;
			}
		}
		return Count;
	}

	/** Every puzzle has as many triggers as its spec and its lamps say, each in a cell of its arena. */
	void CheckCounts(FAutomationTestBase& Test, const ALevelRoomsBuilder& Builder, const TCHAR* Case)
	{
		const FLevelRoomLayout& Layout = Builder.GetLayout();
		for (int32 Index = 0; Index < Builder.GetPuzzles().Num(); ++Index)
		{
			const AArenaPuzzle* Puzzle = Builder.GetPuzzles()[Index];
			if (!IsValid(Puzzle))
			{
				// No slots for it (LevelGenerationRules B9): no puzzle, no triggers.
				Test.TestEqual(FString::Printf(TEXT("%s: no puzzle only without triggers"), Case), Layout.Puzzles[Index].Spec.TriggerCount, 0);
				continue;
			}
			Test.TestEqual(FString::Printf(TEXT("%s: the rolled trigger count"), Case), Puzzle->Triggers.Num(), Layout.Puzzles[Index].Spec.TriggerCount);
			Test.TestEqual(FString::Printf(TEXT("%s: the spec counts them"), Case), Puzzle->Spec.TriggerCount, Puzzle->Triggers.Num());
			for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
			{
				const FLevelCell Cell = Builder.GetGeometry().FindCell(Trigger->GetActorLocation() + FVector(0.0, 0.0, 1.0));
				Test.TestEqual(FString::Printf(TEXT("%s: in its arena"), Case), Layout.GetBlockAt(Cell), Layout.Puzzles[Index].Block);
				Test.TestTrue(FString::Printf(TEXT("%s: buttons"), Case), Trigger->IsA<AArenaButtonTrigger>());
			}
		}
	}

	FString DescribeDecor(const ALevelRoomsBuilder& Builder)
	{
		FString Text;
		for (const UClass* Class : {ATargetPoint::StaticClass(), APuzzleSlotsTestDecor::StaticClass()})
		{
			for (const AActor* Decor : GetOf(Builder, Class))
			{
				Text += FString::Printf(TEXT("%s@%s;"), *Class->GetName(), *Decor->GetActorLocation().ToCompactString());
			}
		}
		return Text;
	}
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsBuildTest, "TypicalShooter.PuzzleSlots.Build", RunBuildTest::Flags)
bool FPuzzleSlotsBuildTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	constexpr int32 Seed = 14; // a level whose arenas have walls for every rolled trigger (some seeds do not: R8)

	// Slot decor as common as plain decor: every trigger on a slot.
	ALevelRoomsBuilder* Builder = Build(*Fixture.World, 1.f, Seed);
	const int32 Triggers = GetTriggers(*Builder).Num();
	if (!TestTrue(TEXT("Puzzles with triggers"), Triggers > 0))
	{
		return false;
	}
	CheckCounts(*this, *Builder, TEXT("Slots"));
	TestEqual(TEXT("Every trigger stands in a slot of slot decor"), CountOnSlots(*Builder), Triggers);

	// Slot decor almost never picked: plain decor is swapped for it, as much as the triggers need.
	Builder->Destroy();
	Builder = Build(*Fixture.World, 0.0001f, Seed);
	CheckCounts(*this, *Builder, TEXT("Swapped"));
	TestEqual(TEXT("Swapped: every trigger in a slot"), CountOnSlots(*Builder), GetTriggers(*Builder).Num());
	TestEqual(TEXT("Swapped: no more slot decor than triggers"), GetOf(*Builder, APuzzleSlotsTestDecor::StaticClass()).Num(),
		GetTriggers(*Builder).Num());
	const FString Decor = DescribeDecor(*Builder);
	Builder->GenerateAndBuild(Seed);
	TestEqual(TEXT("The same decor for the same seed (as on clients)"), DescribeDecor(*Builder), Decor);

	// No slot decor: only the pillars' slots take triggers, none stands at a bare wall.
	Builder->Destroy();
	Builder = Build(*Fixture.World, 0.f, Seed);
	CheckCounts(*this, *Builder, TEXT("No slot decor"));
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	for (const AArenaPuzzleTrigger* Trigger : GetTriggers(*Builder))
	{
		const FLevelCell Cell = Builder->GetGeometry().FindCell(Trigger->GetActorLocation() + FVector(0.0, 0.0, 1.0));
		TestTrue(TEXT("No slot decor: a trigger only at a pillar"), Layout.Covers.ContainsByPredicate([&Cell](const FLevelCoverSpot& Spot)
		{
			return Spot.IsPillar() && LevelRooms::GetCoverCells(Spot).Contains(Cell);
		}));
	}
	return true;
}

#endif
