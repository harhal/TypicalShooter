// Tests for solving an arena puzzle (ArenaPuzzles R5-R7): active after the arena is cleared, counting triggers, timer
// and reset, follow-up fight, mechanisms.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "TileTestContent.h"
#include "EngineUtils.h"
#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Items/GameItemSettings.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Tests/TestEnemies.h"

namespace ArenaPuzzlesProgressTest
{
	struct FSetup
	{
		ShootingTest::FWorldFixture Fixture{true};
		ALevelArena* Arena = nullptr;
		AArenaPuzzle* Puzzle = nullptr;
		TSharedRef<int32> SolvedCount = MakeShared<int32>(0);

		FSetup()
		{
			const FLevelRoomGeometry Geometry{800.f, 600.f};
			const FTransform Transform(Geometry.GetCellLocation(FLevelCell(0, 0, 0)));
			Arena = Fixture.World->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), Transform);
			Arena->Cells = {FLevelCell(0, 0, 0), FLevelCell(1, 0, 0)};
			Arena->Geometry = Geometry;
			Arena->SpawnPoints = {FTransform(Geometry.GetCellLocation(FLevelCell(0, 0, 0)))};
			Arena->FirstWaveDelay = 0.1f;
			Arena->FinishSpawning(Transform);
		}

		FEnemyWave MakeWave() const
		{
			FEnemyWave Wave;
			Wave.Enemies.Add({ATestEnemy::StaticClass(), 1});
			return Wave;
		}

		template <typename TTrigger>
		TArray<TObjectPtr<AArenaPuzzleTrigger>> SpawnTriggers(const int32 Count) const
		{
			TArray<TObjectPtr<AArenaPuzzleTrigger>> Triggers;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Triggers.Add(TileTestContent::SpawnSlotObject<TTrigger>(*Fixture.World,
					LevelSlotObjects::FromTrigger(GetDefault<TTrigger>()->GetKind()), FVector(100.f * Index, 300.f, 0.f)));
			}
			return Triggers;
		}

		/** Spawns the puzzle; Configure fills it before FinishSpawning. */
		void SpawnPuzzle(const EArenaPuzzleKind Kind, TFunctionRef<void(AArenaPuzzle&)> Configure)
		{
			Puzzle = Fixture.World->SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), FTransform::Identity);
			Puzzle->Spec.Kind = Kind;
			Puzzle->Arena = Arena;
			Configure(*Puzzle);
			Puzzle->Spec.TriggerCount = Puzzle->GetTriggerCount();
			Puzzle->FinishSpawning(FTransform::Identity);
			TSharedRef<int32> Count = SolvedCount;
			Puzzle->GetStates()->GetPoweringChangedDelegate().AddLambda([Count](ULevelStateComponent*) { ++*Count; });
		}

		void KillEnemies() const
		{
			for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
			{
				It->Destroy();
			}
		}

		/** One fight of one enemy, won. */
		void WinFight(const TArray<FEnemyWave>& Waves) const
		{
			Arena->StartFight(Waves);
			FinishCurrentFight();
		}

		void FinishCurrentFight() const
		{
			Fixture.Tick(0.5f);
			KillEnemies();
			Fixture.Tick(0.5f);
		}

		void Press(AArenaPuzzleTrigger* Button) const
		{
			IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
		}

		void Hit(AArenaPuzzleTrigger* Target) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
			IShotDamageReceiver::FindOnActor(Target)->ReceiveShotDamage(Damage, FHitResult());
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesProgressButtonsTest, "TypicalShooter.ArenaPuzzles.Progress.Buttons", ShootingTest::Flags)
bool FArenaPuzzlesProgressButtonsTest::RunTest(const FString& Parameters)
{
	ArenaPuzzlesProgressTest::FSetup Setup;
	const TArray<TObjectPtr<AArenaPuzzleTrigger>> Buttons = Setup.SpawnTriggers<AArenaButtonTrigger>(2);
	Setup.SpawnPuzzle(EArenaPuzzleKind::PressAllButtons, [&](AArenaPuzzle& Puzzle) { Puzzle.Triggers = Buttons; });
	AArenaPuzzle* Puzzle = Setup.Puzzle;

	TestEqual(TEXT("Waits for the arena"), Puzzle->GetState(), EArenaPuzzleState::Waiting);
	Setup.Press(Buttons[0]);
	TestFalse(TEXT("Not counted before the arena is cleared"), Buttons[0]->IsCounted());

	Setup.WinFight({Setup.MakeWave()});
	TestEqual(TEXT("Active after the arena is cleared"), Puzzle->GetState(), EArenaPuzzleState::Active);
	Setup.Press(Buttons[0]);
	TestEqual(TEXT("One counted"), Puzzle->GetCountedCount(), 1);
	TestFalse(TEXT("Not solved yet"), Puzzle->IsSolved());
	Setup.Press(Buttons[1]);
	TestTrue(TEXT("All counted: solved"), Puzzle->IsSolved());
	TestEqual(TEXT("Solved broadcast once"), *Setup.SolvedCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesProgressTimedTest, "TypicalShooter.ArenaPuzzles.Progress.Timed", ShootingTest::Flags)
bool FArenaPuzzlesProgressTimedTest::RunTest(const FString& Parameters)
{
	ArenaPuzzlesProgressTest::FSetup Setup;
	const TArray<TObjectPtr<AArenaPuzzleTrigger>> Targets = Setup.SpawnTriggers<AArenaTargetTrigger>(2);
	Setup.SpawnPuzzle(EArenaPuzzleKind::HitAllTargetsTimed, [&](AArenaPuzzle& Puzzle)
	{
		Puzzle.Triggers = Targets;
		Puzzle.Spec.TimeLimit = 3.f;
	});
	AArenaPuzzle* Puzzle = Setup.Puzzle;
	Setup.WinFight({Setup.MakeWave()});

	Setup.Fixture.Tick(5.f);
	TestEqual(TEXT("No timer before the first trigger"), Puzzle->GetTimeLeft(), 0.f);
	Setup.Hit(Targets[0]);
	TestTrue(TEXT("The first trigger starts the timer"), Puzzle->GetTimeLeft() > 2.5f);
	Setup.Fixture.Tick(1.f);
	TestTrue(TEXT("The timer runs down"), Puzzle->GetTimeLeft() < 2.5f && Puzzle->GetTimeLeft() > 0.f);
	Setup.Fixture.Tick(2.5f);
	TestEqual(TEXT("Timed out: nothing counted"), Puzzle->GetCountedCount(), 0);
	TestFalse(TEXT("Timed out: its triggers reset"), Targets[0]->IsCounted());
	TestEqual(TEXT("Timed out: no timer"), Puzzle->GetTimeLeft(), 0.f);
	TestEqual(TEXT("Timed out: still active, can retry"), Puzzle->GetState(), EArenaPuzzleState::Active);

	Setup.Hit(Targets[0]);
	Setup.Fixture.Tick(1.f);
	Setup.Hit(Targets[1]);
	TestTrue(TEXT("In time: solved"), Puzzle->IsSolved());
	Setup.Fixture.Tick(5.f);
	TestTrue(TEXT("A solved puzzle never resets"), Puzzle->IsSolved() && Targets[0]->IsCounted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesProgressFollowUpTest, "TypicalShooter.ArenaPuzzles.Progress.FollowUp", ShootingTest::Flags)
bool FArenaPuzzlesProgressFollowUpTest::RunTest(const FString& Parameters)
{
	ArenaPuzzlesProgressTest::FSetup Setup;
	const TArray<TObjectPtr<AArenaPuzzleTrigger>> Buttons = Setup.SpawnTriggers<AArenaButtonTrigger>(1);
	Setup.SpawnPuzzle(EArenaPuzzleKind::PressButton, [&](AArenaPuzzle& Puzzle)
	{
		Puzzle.Triggers = Buttons;
		Puzzle.Spec.FollowUp = EArenaPuzzleFollowUp::Wave;
		Puzzle.FollowUpWaves = {Setup.MakeWave()};
	});
	AArenaPuzzle* Puzzle = Setup.Puzzle;
	Setup.WinFight({Setup.MakeWave()});

	Setup.Press(Buttons[0]);
	TestEqual(TEXT("All counted: the follow-up fight"), Puzzle->GetState(), EArenaPuzzleState::FollowUp);
	TestTrue(TEXT("The arena fights again"), Setup.Arena->IsFighting());
	TestFalse(TEXT("Not solved during the fight"), Puzzle->IsSolved());
	Setup.FinishCurrentFight();
	TestTrue(TEXT("Follow-up won: solved"), Puzzle->IsSolved());
	TestEqual(TEXT("Solved broadcast once"), *Setup.SolvedCount, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesProgressMechanismsTest, "TypicalShooter.ArenaPuzzles.Progress.Mechanisms", ShootingTest::Flags)
bool FArenaPuzzlesProgressMechanismsTest::RunTest(const FString& Parameters)
{
	ArenaPuzzlesProgressTest::FSetup Setup;
	TArray<TObjectPtr<ALevelMechanism>> Mechanisms;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		Mechanisms.Add(Setup.Fixture.World->SpawnActor<ALevelMechanism>(FVector(300.f * Index, -300.f, 0.f), FRotator::ZeroRotator));
	}
	Setup.SpawnPuzzle(EArenaPuzzleKind::PowerMechanisms, [&](AArenaPuzzle& Puzzle) { Puzzle.Mechanisms = Mechanisms; });
	AArenaPuzzle* Puzzle = Setup.Puzzle;

	Mechanisms[0]->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestEqual(TEXT("Waiting: mechanisms not counted yet"), Puzzle->GetCountedCount(), 0);
	Setup.WinFight({Setup.MakeWave()});
	TestEqual(TEXT("Cleared: the powered mechanism counts"), Puzzle->GetCountedCount(), 1);
	Mechanisms[1]->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("All powered: solved"), Puzzle->IsSolved());
	return true;
}

#endif
