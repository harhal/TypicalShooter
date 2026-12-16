// A puzzle's lamps and the mechanisms stand in slots of their kind, not at heights and offsets of the code (BiomeSettings
// R19); no slot, no object: the bypass door is broken, the puzzle is fitted or left out. Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestActors.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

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
	const ULevelBiome* Biome = MakeBiome(ALevelTileTestSlotDoor::StaticClass(), ALevelTileTestSlotPodium::StaticClass());
	const ULevelBiome* Bare = MakeBiome(ALevelTileTestSlotDoor::StaticClass(), ALevelTileTestBarePodium::StaticClass());
	int32 OnPoints = 0;
	int32 OnDoors = 0;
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
				TestTrue(TEXT("Lamps in the slot of the reward point's tile"), Point && StandsInSlot(Point->GetOwner(), ELevelSlotKind::Lamps, *Puzzle));
			}
			else
			{
				++OnDoors;
				const int32 Door = Layout.FindDoor(Layout.GetBlockAt(Layout.Rewards[Spot.Reward].Cell), Spot.Block);
				TestTrue(TEXT("Lamps in the door's slot"), Builder->GetDoors().IsValidIndex(Door) && StandsInSlot(Builder->GetDoors()[Door], ELevelSlotKind::Lamps, *Puzzle));
			}
		}
		Builder->Destroy();

		Builder = Build(*Fixture.World, *Bare, Seed, EArenaPuzzleKind::PressAllButtons);
		for (int32 Index = 0; Index < Builder->GetPuzzles().Num(); ++Index)
		{
			TestTrue(TEXT("No lamp slot on the reward's tile: no puzzle"), !IsUpgraded(Builder->GetLayout(), Index) || !Builder->GetPuzzles()[Index]);
		}
		Builder->Destroy();
	}
	TestTrue(TEXT("Lamps on reward points and doors seen"), OnPoints > 0 && OnDoors > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsMechanismsTest, "TypicalShooter.PuzzleSlots.Mechanisms", RunBuildTest::Flags)
bool FPuzzleSlotsMechanismsTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsPropSlotsTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ULevelBiome* Biome = MakeBiome(ALevelTileTestSlotDoor::StaticClass(), ALevelGreyRewardPodium::StaticClass());
	const ULevelBiome* Bare = MakeBiome(ALevelTileTestBareDoor::StaticClass(), ALevelGreyRewardPodium::StaticClass(), false);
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
