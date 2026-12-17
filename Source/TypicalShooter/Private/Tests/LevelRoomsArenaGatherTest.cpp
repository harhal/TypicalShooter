// Tests for the fights of an arena waiting for the players (LevelRooms R9a): no enemies until every player is in the
// arena; meanwhile a door is sealed only while nobody is behind it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

namespace LevelRoomsArenaGatherTest
{
	/** An arena, won unless told otherwise, of two cells with a door at either end, a one cell room behind each. */
	struct FSetup
	{
		ShootingTest::FWorldFixture Fixture{true};
		FLevelRoomGeometry Geometry{800.f, 600.f};
		const FLevelCell WestRoom{-1, 0, 0}, West{0, 0, 0}, East{1, 0, 0}, EastRoom{2, 0, 0};
		ALevelDoor* WestDoor = nullptr;
		ALevelDoor* EastDoor = nullptr;
		ALevelArena* Arena = nullptr;

		explicit FSetup(const bool bWon = true)
		{
			WestDoor = SpawnDoor(West, ELevelCellDir::Left);
			EastDoor = SpawnDoor(East, ELevelCellDir::Right);
			const FTransform At(Geometry.GetCellLocation(West));
			Arena = Fixture.World->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), At);
			Arena->Cells = {West, East};
			Arena->Geometry = Geometry;
			Arena->SpawnPoints = {At};
			Arena->FirstWaveDelay = 0.1f;
			Arena->Doors = {WestDoor, EastDoor};
			Arena->CellsBehindDoors.Add(WestDoor, {WestRoom});
			Arena->CellsBehindDoors.Add(EastDoor, {EastRoom});
			Arena->Waves = {MakeWave()};
			Arena->FinishSpawning(At);
			if (bWon)
			{
				Arena->StartFight(Arena->Waves);
				WinFight();
			}
		}

		ALevelDoor* SpawnDoor(const FLevelCell& Cell, const ELevelCellDir Dir) const
		{
			const FTransform At = Geometry.GetFaceTransform(Cell, Dir);
			ALevelDoor* Door = Fixture.World->SpawnActorDeferred<ALevelDoor>(ALevelDoor::StaticClass(), At);
			Door->SetState(ELevelDoorState::Arena);
			Door->FinishSpawning(At);
			return Door;
		}

		static FEnemyWave MakeWave()
		{
			FEnemyWave Wave;
			Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 1});
			return Wave;
		}

		FVector In(const FLevelCell& Cell) const { return Geometry.GetCellLocation(Cell) + FVector(0.f, 0.f, 90.f); }
		APawn* SpawnPlayer(const FLevelCell& Cell) const { return Fixture.World->SpawnActor<ADefaultPawn>(In(Cell), FRotator::ZeroRotator); }

		bool HasEnemies() const { return static_cast<bool>(TActorIterator<AEnemyCharacter>(Fixture.World)); }
		bool IsSealed(const bool bWest, const bool bEast) const { return WestDoor->IsArenaLocked() == bWest && EastDoor->IsArenaLocked() == bEast; }

		void WinFight() const
		{
			Fixture.Tick(0.5f);
			for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
			{
				It->Destroy();
			}
			Fixture.Tick(0.5f);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsArenaGatherTest, "TypicalShooter.LevelRooms.ArenaGather.Doors", ShootingTest::Flags)
bool FLevelRoomsArenaGatherTest::RunTest(const FString& Parameters)
{
	const LevelRoomsArenaGatherTest::FSetup S;
	S.SpawnPlayer(S.East);
	APawn* Late = S.SpawnPlayer(S.EastRoom);

	TestTrue(TEXT("The follow-up is accepted"), S.Arena->StartFightWithAll({S.MakeWave()}));
	TestFalse(TEXT("... once"), S.Arena->StartFightWithAll({S.MakeWave()}));
	TestFalse(TEXT("No other fight starts meanwhile"), S.Arena->CanStartFight() || S.Arena->StartFight({S.MakeWave()}));
	TestTrue(TEXT("Only the door with nobody behind is sealed"), S.IsSealed(true, false));
	S.Fixture.Tick(2.f);
	TestTrue(TEXT("No enemies while a player is outside"), !S.Arena->IsFighting() && !S.HasEnemies());

	Late->SetActorLocation(S.In(S.WestRoom));
	S.Fixture.Tick(0.5f);
	TestTrue(TEXT("The seal follows the player round to the other door"), S.IsSealed(false, true));
	Late->SetActorLocation(S.WestDoor->GetActorLocation() + FVector(20.f, 0.f, 90.f));
	S.Fixture.Tick(0.5f);
	TestFalse(TEXT("Not yet with the player in the doorway: a step back would shut them out"), S.Arena->IsFighting());

	Late->SetActorLocation(S.In(S.West));
	S.Fixture.Tick(1.f);
	TestTrue(TEXT("Everybody inside: the fight, every door sealed"), S.Arena->IsFighting() && S.HasEnemies() && S.IsSealed(true, true));
	S.WinFight();
	TestTrue(TEXT("Won: the doors are free"), S.Arena->IsCleared() && S.IsSealed(false, false));

	Late->SetActorLocation(S.In(S.EastRoom));
	S.Arena->StartFightWithAll({S.MakeWave()});
	Late->Destroy();
	S.Fixture.Tick(1.f);
	TestTrue(TEXT("Who left the game is not waited for"), S.Arena->IsFighting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsArenaGatherFirstFightTest, "TypicalShooter.LevelRooms.ArenaGather.FirstFight", ShootingTest::Flags)
bool FLevelRoomsArenaGatherFirstFightTest::RunTest(const FString& Parameters)
{
	const LevelRoomsArenaGatherTest::FSetup S(false);
	S.SpawnPlayer(S.West);
	APawn* Late = S.SpawnPlayer(S.WestRoom);
	S.Fixture.Tick(2.f);
	TestTrue(TEXT("One of two entered: no enemies"), !S.Arena->IsFighting() && !S.HasEnemies());
	TestTrue(TEXT("The way on is sealed, the way in is not"), S.IsSealed(false, true));
	Late->SetActorLocation(S.In(S.East));
	S.Fixture.Tick(1.f);
	TestTrue(TEXT("Both inside: the first fight"), S.Arena->IsFighting() && S.HasEnemies() && S.IsSealed(true, true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsArenaGatherPuzzleTest, "TypicalShooter.LevelRooms.ArenaGather.Puzzle", ShootingTest::Flags)
bool FLevelRoomsArenaGatherPuzzleTest::RunTest(const FString& Parameters)
{
	const LevelRoomsArenaGatherTest::FSetup S;
	AArenaPuzzleTrigger* Button = S.Fixture.World->SpawnActor<AArenaButtonTrigger>(S.Geometry.GetCellLocation(S.East), FRotator::ZeroRotator);
	AArenaPuzzle* Puzzle = S.Fixture.World->SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), FTransform::Identity);
	Puzzle->Spec.Kind = EArenaPuzzleKind::PressButton;
	Puzzle->Spec.FollowUp = EArenaPuzzleFollowUp::Wave;
	Puzzle->Arena = S.Arena;
	Puzzle->Triggers = {Button};
	Puzzle->FollowUpWaves = {S.MakeWave()};
	Puzzle->FinishSpawning(FTransform::Identity);
	APawn* Player = S.SpawnPlayer(S.EastRoom);

	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Press);
	S.Fixture.Tick(2.f);
	TestTrue(TEXT("Solved from the next room: the wave waits"), Puzzle->GetState() == EArenaPuzzleState::FollowUp && !S.Arena->IsFighting() && !S.HasEnemies());
	TestFalse(TEXT("The player can get in"), S.EastDoor->IsArenaLocked());
	Player->SetActorLocation(S.In(S.East));
	S.Fixture.Tick(1.f);
	TestTrue(TEXT("Inside: the wave"), S.Arena->IsFighting() && S.HasEnemies());
	S.WinFight();
	TestTrue(TEXT("Won: solved"), Puzzle->IsSolved());
	return true;
}

#endif
