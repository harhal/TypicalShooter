// The puzzle of a reward room off a corridor (LevelGenerationRules A7): active at once, its reward waits behind the sealed
// wall; solved, the wall opens at once — a corridor has no encounter, so no follow-up fight even when the chances ask for
// one (BiomeSettings R6b).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "PuzzleSlotsTestDecor.h"
#include "RunBuildTestFixture.h"
#include "EngineUtils.h"
#include "InteractionComponent.h"
#include "ItemsContainer.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace ArenaPuzzlesBlockPuzzleTest
{
	ALevelRoomsBuilder* Build(UWorld& World, const int32 Seed)
	{
		ULevelBiome* Biome = RunBuildTest::MakeBiome();
		// Every wall carries a trigger slot: puzzles take slots of any placed tile (BiomeSettings T2b).
		const TSoftClassPtr<AActor> SlotWall(APuzzleSlotsTestDecor::StaticClass());
		LevelBiomeTest::SetTileSet(*Biome, LevelBiomeTest::MakeSet({{ELevelTileRole::Wall, SlotWall}}));
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms = LevelRoomsTest::MakeParams();
		Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(0.f);
		Builder->Rooms.BonusElevatorCount = {0, 0};
		Builder->Rooms.RewardRoomCount = {1, 1};
		Builder->Rooms.SideRewardRoomShare = 1.f;
		FArenaPuzzleChances& Chances = Builder->Rooms.Puzzles.SecretRoom;
		Chances.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
		Chances.WaveChance = 1.f;
		Chances.BossChance = 0.f;
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(Seed);
		return Builder;
	}

	/** Index of the level's corridor / normal room puzzle with triggers built; INDEX_NONE if none. */
	int32 FindBlockPuzzle(const ALevelRoomsBuilder& Builder)
	{
		const FLevelRoomLayout& Layout = Builder.GetLayout();
		for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
		{
			const ELevelRoomKind Kind = Layout.Blocks[Layout.Puzzles[Index].Block].Kind;
			const bool bSide = Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal;
			// None where a reward room's wall is destructible instead (LevelGenerationRules A8).
			const AArenaPuzzle* Puzzle = Builder.GetPuzzles().IsValidIndex(Index) ? Builder.GetPuzzles()[Index].Get() : nullptr;
			if (bSide && Puzzle && !Puzzle->Triggers.IsEmpty())
			{
				return Index;
			}
		}
		return INDEX_NONE;
	}

	/** Door actors of Host to other blocks (not its reward room's sealed wall). */
	TArray<ALevelDoor*> GetHostDoors(const ALevelRoomsBuilder& Builder, const int32 Host)
	{
		TArray<ALevelDoor*> Result;
		for (const int32 Door : Builder.GetLayout().GetDoorsOf(Host))
		{
			ALevelDoor* Actor = Builder.GetDoors().IsValidIndex(Door) ? Builder.GetDoors()[Door].Get() : nullptr;
			if (Actor && Actor->GetState() != ELevelDoorState::Secret)
			{
				Result.Add(Actor);
			}
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesBlockPuzzleTest, "TypicalShooter.ArenaPuzzles.BlockPuzzle", RunBuildTest::Flags)
bool FArenaPuzzlesBlockPuzzleTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesBlockPuzzleTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelRoomsBuilder* Builder = Build(World, 1);
	int32 Index = FindBlockPuzzle(*Builder);
	for (int32 Seed = 2; Seed <= 10 && Index == INDEX_NONE; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		Index = FindBlockPuzzle(*Builder);
	}
	if (!TestNotEqual(TEXT("A level with a corridor / normal room puzzle"), Index, int32(INDEX_NONE)))
	{
		return false;
	}
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
	AArenaPuzzle* Puzzle = Builder->GetPuzzles()[Index];
	const FLevelCell RewardCell = Layout.Rewards[Spot.Reward].Cell;
	ALevelDoor* Wall = Builder->GetDoors()[Layout.FindDoor(Layout.GetBlockAt(RewardCell), Spot.Block)];
	const TArray<ALevelDoor*> HostDoors = GetHostDoors(*Builder, Spot.Block);

	Fixture.Tick(0.5f);
	TestEqual(TEXT("Active at once, no fight first"), Puzzle->GetState(), EArenaPuzzleState::Active);
	TestFalse(TEXT("No follow-up fight in a corridor, though the chances ask for a wave"), Puzzle->GetProgress().bFollowUp);
	TestFalse(TEXT("The reward room is sealed"), Wall->GetStates()->IsPowered());
	bool bReward = false;
	for (TActorIterator<AItemsContainer> It(&World); It; ++It)
	{
		bReward |= Builder->GetGeometry().FindCell(It->GetActorLocation()) == RewardCell;
	}
	TestTrue(TEXT("Its reward waits inside"), bReward);
	TestTrue(TEXT("The block's doors are not locked"), !HostDoors.IsEmpty() && !HostDoors.ContainsByPredicate([](const ALevelDoor* Door) { return Door->IsArenaLocked(); }));

	for (AArenaPuzzleTrigger* Button : Puzzle->Triggers)
	{
		IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	}
	Fixture.Tick(2.f);
	TestTrue(TEXT("Solved at once"), Puzzle->IsSolved());
	TestFalse(TEXT("The doors never lock"), HostDoors.ContainsByPredicate([](const ALevelDoor* Door) { return Door->IsArenaLocked(); }));
	TestFalse(TEXT("No enemies come"), TActorIterator<AEnemyCharacter>(&World) ? true : false);
	TestTrue(TEXT("The reward room opens"), Wall->GetStates()->IsPowered());
	return true;
}

#endif
