// End-to-end check of arena puzzles in Play In Editor on Lvl_Rooms (ArenaPuzzles, iteration 8): the biome's puzzle
// content (trigger and puzzle prefabs) is in use; a level with an upgraded reward puzzle is built (other seeds if
// needed); clearing its arena activates the puzzle, counting its triggers (and winning its follow-up fight) solves it
// and the upgraded reward appears. Triggers are counted through their own entry points (interaction, shot damage, a
// soul in a mechanism), not by aiming. In a rendering editor it saves Saved/Screenshots/WindowsEditor/
// ArenaPuzzlesFlow_Lamps.png and ArenaPuzzlesFlow_Solved.png. Loads Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/World.h"
#include "EngineUtils.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "GameFramework/PlayerController.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "PowerGrid/PowerSourceItems.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/PIETestWorld.h"
#include "UnrealClient.h"

namespace ArenaPuzzlesFlowTest
{
	const TCHAR* RoomsMap = TEXT("/Game/LevelGen/Lvl_Rooms");
	const TCHAR* DefaultMap = TEXT("/Game/FirstPerson/Lvl_FirstPerson");

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TWeakObjectPtr<AArenaPuzzle> Puzzle;
		int32 RewardsBefore = 0;
		int32 Seed = 0;
		double StepStarted = 0.0;
		bool bFailed = false;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			if (!World.IsValid())
			{
				return false;
			}
			PIETestWorld::RemoveOtherPlayerPawns(*World);
			Controller = World->GetFirstPlayerController();
			Player = Controller.IsValid() ? Controller->GetPawn() : nullptr;
			for (TActorIterator<ALevelRoomsBuilder> It(World.Get()); It; ++It)
			{
				Builder = *It;
			}
			return Player.IsValid() && Builder.IsValid() && Builder->GetPieces().Num() > 0;
		}

		bool HasPuzzleContent() const
		{
			const FLevelRoomsBiome& Rooms = Builder->Biome->Rooms;
			return !Rooms.TargetTrigger.IsNull() && !Rooms.DestructibleTrigger.IsNull() && !Rooms.ButtonTrigger.IsNull() && !Rooms.PuzzleClass.IsNull();
		}

		/** A puzzle opening an upgraded reward; otherwise the level is rebuilt with the next seed. */
		bool FindUpgradedPuzzle()
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			for (int32 Index = 0; Index < Builder->GetPuzzles().Num(); ++Index)
			{
				AArenaPuzzle* Candidate = Builder->GetPuzzles()[Index];
				if (IsValid(Candidate) && Layout.Rewards[Layout.Puzzles[Index].Reward].Kind == ELevelRewardKind::Upgraded)
				{
					Puzzle = Candidate;
					return true;
				}
			}
			Builder->GenerateAndBuild(++Seed);
			return false;
		}

		/** Its triggers are of the biome's prefab classes. */
		bool TriggersOfBiomeClasses() const
		{
			const FLevelRoomsBiome& Rooms = Builder->Biome->Rooms;
			return !Puzzle->Triggers.ContainsByPredicate([&Rooms](const AArenaPuzzleTrigger* Trigger)
			{
				const TSoftClassPtr<AArenaPuzzleTrigger>& Class = Trigger->GetKind() == EArenaTriggerKind::Target ? Rooms.TargetTrigger
					: Trigger->GetKind() == EArenaTriggerKind::Destructible ? Rooms.DestructibleTrigger : Rooms.ButtonTrigger;
				return Trigger->GetClass() != Class.LoadSynchronous();
			}) && Puzzle->GetClass() == Rooms.PuzzleClass.LoadSynchronous();
		}

		/** The player on Cell of the puzzle's arena, looking at the puzzle's lamps. */
		bool StandLookingAtLamps(const int32 Cell) const
		{
			const ALevelArena* Arena = Puzzle->Arena;
			const FVector Spot = Builder->GetGeometry().GetCellLocation(Arena->Cells[Cell % Arena->Cells.Num()]) + FVector(0.f, 0.f, 100.f);
			const FRotator Look = (Puzzle->GetActorLocation() - Spot - FVector(0.f, 0.f, 60.f)).Rotation();
			Controller->SetControlRotation(Look);
			return Player->TeleportTo(Spot, FRotator(0.f, Look.Yaw, 0.f));
		}

		void KillEnemies() const
		{
			for (TActorIterator<AEnemyCharacter> It(World.Get()); It; ++It)
			{
				It->Destroy();
			}
		}

		void CountTriggers() const
		{
			for (AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
			{
				if (Trigger->GetKind() == EArenaTriggerKind::Button)
				{
					IPlayerInteractive::Execute_Interact(Trigger, EInteractionType::Open);
				}
				else if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Trigger))
				{
					FShotDamage Damage;
					Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10000.f);
					Receiver->ReceiveShotDamage(Damage, FHitResult());
				}
			}
			for (ALevelMechanism* Mechanism : Puzzle->Mechanisms)
			{
				Mechanism->InventoryComponent->AddItem(PowerSourceItems::MakeSoul(), FHhAxialCoord(0, 0));
			}
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout,
		TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			if (State->bFailed)
			{
				return true;
			}
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			if (Condition())
			{
				Test->AddInfo(FString::Printf(TEXT("%s (%.1f s)"), *What, Now - State->StepStarted));
				State->StepStarted = 0.0;
				return true;
			}
			if (Now - State->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				State->bFailed = true;
				return true;
			}
			return false;
		}));
	}

	void Screenshot(const TSharedRef<FState>& State, const TCHAR* Name)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Name]()
		{
			if (!State->bFailed && FApp::CanEverRender())
			{
				FScreenshotRequest::RequestScreenshot(Name, true, false);
			}
		}, 0.5f));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesFlowTest, "TypicalShooter.ArenaPuzzles.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FArenaPuzzlesFlowTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(RoomsMap));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built a level"), 20.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The biome has puzzle triggers and a puzzle class"), 1.0, [State]() { return State->HasPuzzleContent(); });
	WaitUntil(this, State, TEXT("A level with an upgraded reward puzzle"), 20.0, [State]() { return State->FindUpgradedPuzzle(); });
	WaitUntil(this, State, TEXT("Its triggers and the puzzle are the biome's prefabs"), 1.0, [State]() { return State->TriggersOfBiomeClasses(); });
	WaitUntil(this, State, TEXT("The player enters the puzzle's arena"), 1.0, [State]() { return State->StandLookingAtLamps(0); });
	WaitUntil(this, State, TEXT("The arena fights"), 5.0, [State]() { return State->Puzzle->Arena->IsFighting(); });
	WaitUntil(this, State, TEXT("The arena is cleared"), 40.0, [State]()
	{
		State->KillEnemies();
		return State->Puzzle->Arena->IsCleared();
	});
	WaitUntil(this, State, TEXT("Cleared: the puzzle is active"), 2.0, [State]()
	{
		State->RewardsBefore = State->Puzzle->Arena->GetRewardContainers().Num();
		return State->Puzzle->GetState() == EArenaPuzzleState::Active;
	});
	WaitUntil(this, State, TEXT("The player looks at the lamps"), 1.0, [State]() { return State->StandLookingAtLamps(1); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	Screenshot(State, TEXT("ArenaPuzzlesFlow_Lamps"));

	WaitUntil(this, State, TEXT("Its triggers are counted"), 2.0, [State]()
	{
		State->CountTriggers();
		return State->Puzzle->GetCountedCount() == State->Puzzle->Spec.TriggerCount;
	});
	WaitUntil(this, State, TEXT("The puzzle is solved (after its follow-up fight, if any)"), 40.0, [State]()
	{
		State->KillEnemies();
		return State->Puzzle->IsSolved();
	});
	WaitUntil(this, State, TEXT("The upgraded reward appears"), 2.0, [State]()
	{
		return State->Puzzle->Arena->GetRewardContainers().Num() == State->RewardsBefore + 1;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	Screenshot(State, TEXT("ArenaPuzzlesFlow_Solved"));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
