// What a puzzle opens shows its lamps (TileStates R38b); mechanisms stand in slots of their kind, not at heights and offsets
// of the code (BiomeSettings R19); no slot, no object: the bypass is open (TileStates R31), the puzzle is fitted or left out. Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelTileTestActors.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"

namespace PuzzleSlotsPropSlotsTest
{
	constexpr int32 Seeds = 12;

	/** Arenas with slot floors; every style's doors and reward points are Door and Podium. */
	ULevelBiome* MakeBiome(UClass* Door, UClass* Podium, const bool bSlotFloors = true)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		if (bSlotFloors)
		{
			PuzzleSlotsTestDecor::AddSlotDecor(*Biome);
		}
		for (const ULevelRoomStyle* Style : LevelBiomeTest::GetStyles(*Biome))
		{
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::Door, Door);
			LevelBiomeTest::ReplaceTile(*Style, ELevelTileRole::RewardPoint, Podium);
		}
		return Biome;
	}

	ALevelRoomsBuilder* Build(UWorld& World, const ULevelBiome& Biome, const int32 Seed, const EArenaPuzzleKind Kind)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = &Biome;
		Builder->Seed = Seed;
		Builder->Rooms = LevelRoomsTest::MakeParams();
		Builder->Rooms.BypassCount = 2;
		Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.Puzzles.UpgradedReward.Kinds = {{Kind, 1.f}};
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	/** Actor has a slot taking Kind right where Object stands. */
	bool StandsInSlot(const AActor* Actor, const ELevelSlotKind Kind, const AActor& Object)
	{
		TInlineComponentArray<ULevelSlotComponent*> Slots;
		if (Actor)
		{
			Actor->GetComponents(Slots);
		}
		return Slots.ContainsByPredicate([&](const ULevelSlotComponent* Slot)
		{
			return Slot->Accepts(Kind) && Slot->GetComponentLocation().Equals(Object.GetActorLocation(), 1.0);
		});
	}

	bool IsUpgraded(const FLevelRoomLayout& Layout, const int32 Puzzle)
	{
		return Layout.Rewards[Layout.Puzzles[Puzzle].Reward].Kind == ELevelRewardKind::Upgraded;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsLampsTest, "TypicalShooter.PuzzleSlots.Lamps", RunBuildTest::Flags)
bool FPuzzleSlotsLampsTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsPropSlotsTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = MakeBiome(ALevelTileTestSlotDoor::StaticClass(), ALevelTileTestRewardPodium::StaticClass());
	const ULevelBiome* Bare = MakeBiome(ALevelTileTestSlotDoor::StaticClass(), ALevelTileTestBarePodium::StaticClass());
	int32 OnPoints = 0;
	int32 OnDoors = 0;
	int32 Unseen = 0;
	for (int32 Seed = 1; Seed <= Seeds; ++Seed)
	{
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome, Seed, EArenaPuzzleKind::PressAllButtons);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		for (int32 Index = 0; Index < Builder->GetPuzzles().Num(); ++Index)
		{
			const AArenaPuzzle* Puzzle = Builder->GetPuzzles()[Index];
			if (!Puzzle)
			{
				continue;
			}
			const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
			if (IsUpgraded(Layout, Index))
			{
				++OnPoints;
				const ULevelRewardPointComponent* Point = Builder->GetRewardPoint(Spot.Reward);
				const ULevelPowerLampsComponent* Lamps = Point ? Point->FindPowerLamps() : nullptr;
				TestTrue(TEXT("The reward point's tile shows the puzzle"), Lamps && Lamps->IsShowing(*Puzzle->GetStates()));
			}
			else
			{
				++OnDoors;
				const int32 Door = Layout.FindDoor(Layout.GetBlockAt(Layout.Rewards[Spot.Reward].Cell), Spot.Block);
				if (!TestTrue(TEXT("The puzzle's door"), Builder->GetDoors().IsValidIndex(Door)))
				{
					continue;
				}
				int32 Rows = 0;
				for (const ULevelPowerLampsComponent* Lamps : Builder->GetDoors()[Door]->GetPowerLamps())
				{
					if (Lamps->IsShowing(*Puzzle->GetStates()))
					{
						++Rows;
						const FLevelCell Cell = Builder->GetGeometry().FindCell(Lamps->GetComponentLocation() - FVector(0.0, 0.0, 300.0));
						TestEqual(TEXT("On the puzzle's side of the door (TileStates R38d)"), Layout.GetBlockAt(Cell), Spot.Block);
					}
				}
				TestEqual(TEXT("One of the door's rows shows the puzzle"), Rows, 1);
			}
		}
		Builder->Destroy();

		Builder = Build(*Fixture.World, *Bare, Seed, EArenaPuzzleKind::PressAllButtons);
		for (int32 Index = 0; Index < Builder->GetPuzzles().Num(); ++Index)
		{
			if (IsUpgraded(Builder->GetLayout(), Index) && !ArenaPuzzles::HasNoTriggers(Builder->GetLayout().Puzzles[Index].Spec))
			{
				++Unseen;
				TestNotNull(TEXT("No lamps on the reward's tile: the puzzle is there all the same (TileStates R38e)"), Builder->GetPuzzles()[Index].Get());
			}
		}
		Builder->Destroy();
	}
	TestTrue(TEXT("Lamps on reward points and doors seen, puzzles without them too"), OnPoints > 0 && OnDoors > 0 && Unseen > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsMechanismsTest, "TypicalShooter.PuzzleSlots.Mechanisms", RunBuildTest::Flags)
bool FPuzzleSlotsMechanismsTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsPropSlotsTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = MakeBiome(ALevelTileTestSlotDoor::StaticClass(), ALevelTileTestRewardPodium::StaticClass());
	const ULevelBiome* Bare = MakeBiome(ALevelTileTestBareDoor::StaticClass(), ALevelTileTestRewardPodium::StaticClass(), false);
	int32 AtDoors = 0;
	int32 OnTiles = 0;
	for (int32 Seed = 1; Seed <= Seeds; ++Seed)
	{
		ALevelRoomsBuilder* Builder = Build(*Fixture.World, *Biome, Seed, EArenaPuzzleKind::PowerMechanisms);
		const FLevelRoomLayout& Layout = Builder->GetLayout();
		TestEqual(TEXT("A mechanism per spot"), Builder->GetMechanisms().Num(), Layout.Mechanisms.Num());
		for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
		{
			const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
			const ALevelMechanism* Mechanism = Builder->GetMechanisms()[Index];
			if (!TestNotNull(TEXT("Every spot has its mechanism"), Mechanism))
			{
				continue;
			}
			TestTrue(TEXT("It stands on its cell"), Builder->GetGeometry().FindCell(Mechanism->GetActorLocation() + FVector(0.0, 0.0, 1.0)) == Spot.Cell);
			if (Spot.Door != INDEX_NONE)
			{
				++AtDoors;
				TestTrue(TEXT("A bypass mechanism is in its door's slot"), StandsInSlot(Builder->GetDoors()[Spot.Door], ELevelSlotKind::Mechanism, *Mechanism));
			}
			else
			{
				++OnTiles;
				TestTrue(TEXT("A puzzle's mechanism is in a tile's slot"), Builder->GetPieces().ContainsByPredicate(
					[Mechanism](const AActor* Piece) { return StandsInSlot(Piece, ELevelSlotKind::Mechanism, *Mechanism); }));
			}
		}
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const AArenaPuzzle* Puzzle = Builder->GetPuzzles()[Index];
			const bool bMechanisms = Layout.Puzzles[Index].Spec.Kind == EArenaPuzzleKind::PowerMechanisms;
			TestTrue(TEXT("A mechanism puzzle counts the mechanisms placed"), !Puzzle || !bMechanisms
				|| (Puzzle->Mechanisms.Num() > 0 && Puzzle->Mechanisms.Num() == Layout.Puzzles[Index].Spec.TriggerCount));
		}
		Builder->Destroy();

		Builder = Build(*Fixture.World, *Bare, Seed, EArenaPuzzleKind::PowerMechanisms);
		TestTrue(TEXT("No slots: no mechanisms"), Builder->GetLayout().Mechanisms.IsEmpty() && Builder->GetMechanisms().IsEmpty());
		TestFalse(TEXT("... and no bypass doors"), Builder->GetLayout().Doors.ContainsByPredicate(
			[](const FLevelDoor& Door) { return Door.State == ELevelDoorState::Mechanism; }));
		Builder->Destroy();
	}
	TestTrue(TEXT("Mechanisms at doors and on tiles seen"), AtDoors > 0 && OnTiles > 0);
	return true;
}

#endif
