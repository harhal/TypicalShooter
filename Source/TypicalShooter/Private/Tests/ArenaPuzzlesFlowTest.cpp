// End-to-end check of arena puzzles in Play In Editor on Lvl_Rooms (ArenaPuzzles, iteration 8): the biome's puzzle
// content (trigger and puzzle prefabs) is in use; a level with an upgraded reward puzzle is built (other seeds if
// needed); clearing its arena activates the puzzle, counting its triggers (and winning its follow-up fight) solves it
// and the upgraded reward appears. The player counts the triggers as a player would: stands in front of each, aims at
// it, shoots a target / destructible (LMB) and presses E at a button, with real key events
// (UGameViewportClient::InputKey); mechanisms get their soul put in directly. In a rendering editor it saves Saved/Screenshots/WindowsEditor/
// ArenaPuzzlesFlow_Lamps.png and ArenaPuzzlesFlow_Solved.png. Loads Lvl_FirstPerson back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/World.h"
#include "EngineUtils.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "InteractionComponent.h"
#include "TypicalShooterCharacter.h"
#include "Engine/GameViewportClient.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "PowerGrid/PowerSourceItems.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "UnrealClient.h"

namespace ArenaPuzzlesFlowTest
{
	const TCHAR* RoomsMap = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");
	const TCHAR* DefaultMap = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson");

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
		/** The trigger the player works on, and how many polls since it was picked (keys alternate press / release). */
		TWeakObjectPtr<AArenaPuzzleTrigger> Current;
		int32 Polls = 0;
		/** Trigger kinds the next puzzle must have: buttons first, then something to shoot. */
		TArray<EArenaTriggerKind> WantedKinds;
		int32 KeyPresses = 0;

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
			for (const ELevelSlotKind Kind : {ELevelSlotKind::Target, ELevelSlotKind::Destructible, ELevelSlotKind::Button})
			{
				if (!GetObjectClass(Kind))
				{
					return false;
				}
			}
			return true;
		}

		/** Prefabs of the slot objects of Kind in the sets of the biome's arena and corridor styles (each style has its own,
		 *  RunBiomes R3). */
		TArray<UClass*> GetObjectClasses(const ELevelSlotKind Kind) const
		{
			const FLevelBiomeRooms& Rooms = Builder->Biome->Rooms;
			TArray<const ULevelRoomStyle*> Styles = {Rooms.CorridorStyle};
			for (const TArray<FLevelArenaStyleEntry>* Arenas : {&Rooms.BigArenaStyles, &Rooms.SmallArenaStyles})
			{
				for (const FLevelArenaStyleEntry& Entry : *Arenas)
				{
					Styles.Add(Entry.Style);
				}
			}
			TArray<UClass*> Classes;
			for (const ULevelRoomStyle* Style : Styles)
			{
				for (const FLevelSlotObjectEntry& Entry : Style && Style->TileSet ? Style->TileSet->SlotObjects : TArray<FLevelSlotObjectEntry>())
				{
					if (Entry.Object && Entry.Object->Kind == Kind)
					{
						Classes.AddUnique(Entry.Object->Prefab.LoadSynchronous());
					}
				}
			}
			return Classes;
		}

		/** Prefab of the (only) slot object of Kind in the first big arena style's set. */
		UClass* GetObjectClass(const ELevelSlotKind Kind) const
		{
			const TArray<FLevelArenaStyleEntry>& Arenas = Builder->Biome->Rooms.BigArenaStyles;
			const ULevelArenaStyle* Style = Arenas.IsEmpty() ? nullptr : Arenas[0].Style.Get();
			const ULevelSlotObject* Object = Style && Style->TileSet ? LevelSlotObjects::Pick(*Style->TileSet, Kind, 0) : nullptr;
			return Object ? Object->Prefab.LoadSynchronous() : nullptr;
		}

		/**
		 * A puzzle opening an upgraded reward whose triggers are of WantedKinds; otherwise the level is rebuilt with the
		 * next seed.
		 */
		bool FindUpgradedPuzzle()
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			for (int32 Index = 0; Index < Builder->GetPuzzles().Num(); ++Index)
			{
				AArenaPuzzle* Candidate = Builder->GetPuzzles()[Index];
				const FLevelArenaPuzzle& Spec = Layout.Puzzles[Index];
				if (IsValid(Candidate) && Layout.Rewards.IsValidIndex(Spec.Reward) && Layout.Rewards[Spec.Reward].Kind == ELevelRewardKind::Upgraded
					&& WantedKinds.Contains(ArenaPuzzles::GetTriggerKind(Spec.Spec.Kind)))
				{
					Puzzle = Candidate;
					return true;
				}
			}
			Builder->GenerateAndBuild(++Seed);
			return false;
		}

		/** Its triggers are the arena set's slot objects. */
		bool TriggersOfBiomeClasses() const
		{
			return !Puzzle->Triggers.ContainsByPredicate([this](const AArenaPuzzleTrigger* Trigger)
			{
				return !GetObjectClasses(LevelSlotObjects::FromTrigger(Trigger->GetKind())).Contains(Trigger->GetClass());
			});
		}

		/** Of a reward point's power lamps. */
		static constexpr double LampHeight = 220.0;

		/** The player on the arena's cell Cell (or the next one where there is room: cover, a ramp), facing the lamps. */
		bool StandLookingAtLamps(const int32 Cell) const
		{
			const ALevelArena* Arena = Puzzle->Arena;
			for (int32 Offset = 0; Offset < Arena->Cells.Num(); ++Offset)
			{
				const FVector Spot = Builder->GetGeometry().GetCellLocation(Arena->Cells[(Cell + Offset) % Arena->Cells.Num()]) + FVector(0.f, 0.f, 100.f);
				const FRotator Look = (Puzzle->GetActorLocation() + FVector(0.f, 0.f, LampHeight) - Spot - FVector(0.f, 0.f, 60.f)).Rotation();
				if (Player->TeleportTo(Spot, FRotator(0.f, Look.Yaw, 0.f)))
				{
					Controller->SetControlRotation(Look);
					return true;
				}
			}
			return false;
		}

		void KillEnemies() const
		{
			for (TActorIterator<AEnemyCharacter> It(World.Get()); It; ++It)
			{
				It->Destroy();
			}
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			if (UGameViewportClient* ViewportClient = World->GetGameViewport())
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}

		/** Whether a shot from the player's eyes reaches Trigger: nothing else (another puzzle's trigger, a mechanism, a
		 *  reward, cover) in the way, as wide as the muzzle may be off the eyes. */
		bool HasLineOfFire(const AArenaPuzzleTrigger& Trigger, const FVector& Target) const
		{
			FVector Eyes;
			FRotator Unused;
			Player->GetActorEyesViewPoint(Eyes, Unused);
			FHitResult Hit;
			return !Player->GetWorld()->SweepSingleByChannel(Hit, Eyes, Target, FQuat::Identity, ECC_GameTraceChannel1,
				FCollisionShape::MakeSphere(30.f), FCollisionQueryParams(NAME_None, false, Player.Get())) || Hit.GetActor() == &Trigger;
		}

		/** The player Out from Spot, the nearest place with room for the player (walls, cover, a tall arena's wall niche):
		 *  a button presser close by, a shooter further off and only where the line of fire is clear, going around the
		 *  target if needed. */
		bool TeleportNear(const AArenaPuzzleTrigger& Trigger, const FVector& Target, const FVector& Spot, const FVector& Out, const bool bButton) const
		{
			const TArray<float> Distances = bButton ? TArray<float>{90.f, 130.f, 170.f} : TArray<float>{300.f, 200.f, 400.f};
			for (const float Distance : Distances)
			{
				for (const float Yaw : {0.f, 35.f, -35.f, 60.f, -60.f, 90.f, -90.f, 120.f, -120.f, 150.f, -150.f, 180.f})
				{
					const FVector Side = Out.RotateAngleAxis(Yaw, FVector::UpVector);
					if (Player->TeleportTo(Spot + Side * Distance, Side.Rotation() + FRotator(0.f, 180.f, 0.f)) && (bButton || HasLineOfFire(Trigger, Target)))
					{
						return true;
					}
				}
			}
			return false;
		}

		/** The player a short step in front of Trigger (towards the middle of its arena cell), aiming at its body; a shooter
		 * steps aside when something (another trigger, a mechanism, a reward) stands in the line of fire. */
		void StandInFrontOf(const AArenaPuzzleTrigger& Trigger) const
		{
			const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
			const FVector Target = Trigger.GetBody()->Bounds.Origin;
			FVector Cell = Geometry.GetCellLocation(Puzzle->Arena->Cells[0]);
			for (const FLevelCell& Candidate : Puzzle->Arena->Cells)
			{
				const FVector Location = Geometry.GetCellLocation(Candidate);
				// In 3D: a trigger on a two layer arena's mezzanine is reached from the mezzanine, not the floor under it.
				Cell = FVector::Dist(Location, Target) < FVector::Dist(Cell, Target) ? Location : Cell;
			}
			const bool bButton = Trigger.GetKind() == EArenaTriggerKind::Button;
			TeleportNear(Trigger, Target, FVector(Target.X, Target.Y, Cell.Z + 100.f), (Cell - Target).GetSafeNormal2D(), bButton);
			FVector Eyes;
			FRotator Unused;
			Player->GetActorEyesViewPoint(Eyes, Unused);
			Controller->SetControlRotation((Target - Eyes).Rotation());
		}

		/** One poll of a player counting the triggers; true when all are counted. */
		bool CountTriggersAsPlayer()
		{
			for (ALevelMechanism* Mechanism : Puzzle->Mechanisms)
			{
				if (Mechanism->InventoryComponent->GetNumItems() == 0)
				{
					Mechanism->InventoryComponent->AddItem(PowerSourceItems::MakeSoul(), FHhAxialCoord(0, 0));
				}
			}
			if (Current.IsValid() && Current->IsCounted())
			{
				SendKey(EKeys::LeftMouseButton, IE_Released);
				Current.Reset();
			}
			if (!Current.IsValid())
			{
				const TObjectPtr<AArenaPuzzleTrigger>* Next = Puzzle->Triggers.FindByPredicate([](const TObjectPtr<AArenaPuzzleTrigger>& Trigger) { return !Trigger->IsCounted(); });
				if (!Next)
				{
					return Puzzle->GetCountedCount() == Puzzle->Spec.TriggerCount;
				}
				Current = *Next;
				Polls = 0;
			}
			StandInFrontOf(*Current);
			++Polls;
			if (Current->GetKind() != EArenaTriggerKind::Button)
			{
				// Fire as fast as taps allow; semi-automatic weapons need a release between shots.
				SendKey(EKeys::LeftMouseButton, Polls % 2 == 0 ? IE_Pressed : IE_Released);
				KeyPresses += Polls % 2 == 0 ? 1 : 0;
				return false;
			}
			const UInteractionComponent* Interaction = CastChecked<ATypicalShooterCharacter>(Player.Get())->GetInteractionComponent();
			if (Interaction->GetSelectedCandidate() == Current.Get())
			{
				SendKey(EKeys::E, Polls % 2 == 0 ? IE_Pressed : IE_Released);
				KeyPresses += Polls % 2 == 0 ? 1 : 0;
			}
			else if (Polls % 10 == 0)
			{
				const_cast<UInteractionComponent*>(Interaction)->StepSelection(1); // the wheel, when something else is nearer
			}
			return false;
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

namespace ArenaPuzzlesFlowTest
{
	/** Finds (builds) a level whose upgraded reward puzzle has Kinds triggers, clears its arena and solves it as a player. */
	void AddSolveSteps(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const TArray<EArenaTriggerKind>& Kinds,
		const bool bScreenshots)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State, Kinds]()
		{
			State->WantedKinds = Kinds;
			State->KeyPresses = 0;
			State->Current.Reset();
			return true;
		}));
		WaitUntil(Test, State, What, 40.0, [State]() { return State->FindUpgradedPuzzle(); });
		WaitUntil(Test, State, TEXT("Its triggers and the puzzle are the biome's prefabs"), 1.0, [State]() { return State->TriggersOfBiomeClasses(); });
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State]()
		{
			if (State->Puzzle.IsValid())
			{
				Test->AddInfo(FString::Printf(TEXT("Puzzle %s, %d trigger(s)"), *UEnum::GetValueAsString(State->Puzzle->Spec.Kind), State->Puzzle->Spec.TriggerCount));
			}
			return true;
		}));
		WaitUntil(Test, State, TEXT("The player enters the puzzle's arena"), 1.0, [State]() { return State->StandLookingAtLamps(0); });
		WaitUntil(Test, State, TEXT("The arena fights"), 5.0, [State]() { return State->Puzzle->Arena->IsFighting(); });
		WaitUntil(Test, State, TEXT("The arena is cleared"), 40.0, [State]()
		{
			State->KillEnemies();
			return State->Puzzle->Arena->IsCleared();
		});
		WaitUntil(Test, State, TEXT("Cleared: the puzzle is active"), 2.0, [State]()
		{
			State->RewardsBefore = State->Puzzle->Arena->GetRewardContainers().Num();
			return State->Puzzle->GetState() == EArenaPuzzleState::Active;
		});
		WaitUntil(Test, State, TEXT("The player looks at the lamps"), 1.0, [State]() { return State->StandLookingAtLamps(1); });
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
		if (bScreenshots)
		{
			Screenshot(State, TEXT("ArenaPuzzlesFlow_Lamps"));
		}

		WaitUntil(Test, State, TEXT("The player shoots / presses every trigger"), 60.0, [State]() { return State->CountTriggersAsPlayer(); });
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State]()
		{
			State->SendKey(EKeys::LeftMouseButton, IE_Released);
			Test->AddInfo(FString::Printf(TEXT("%d key presses"), State->KeyPresses));
			Test->TestTrue(TEXT("The triggers were counted through key presses"), State->bFailed || State->KeyPresses > 0);
			return true;
		}));
		WaitUntil(Test, State, TEXT("The puzzle is solved (after its follow-up fight, if any)"), 40.0, [State]()
		{
			State->KillEnemies();
			return State->Puzzle->IsSolved();
		});
		WaitUntil(Test, State, TEXT("The upgraded reward appears"), 2.0, [State]()
		{
			return State->Puzzle->Arena->GetRewardContainers().Num() == State->RewardsBefore + 1;
		});
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
		if (bScreenshots)
		{
			Screenshot(State, TEXT("ArenaPuzzlesFlow_Solved"));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesFlowTest, "TypicalShooter.ArenaPuzzles.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FArenaPuzzlesFlowTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(RoomsMap));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built a level"), 20.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("The biome has puzzle triggers and a puzzle class"), 1.0, [State]() { return State->HasPuzzleContent(); });
	AddSolveSteps(this, State, TEXT("A level with a button puzzle on an upgraded reward"), {EArenaTriggerKind::Button}, true);
	AddSolveSteps(this, State, TEXT("A level with a target / destructible puzzle on an upgraded reward"),
		{EArenaTriggerKind::Target, EArenaTriggerKind::Destructible}, false);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	PlayerMortalityTestGuard::RestoreMortality();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(DefaultMap));
	return true;
}

#endif
