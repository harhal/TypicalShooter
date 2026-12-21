// End-to-end check of the power chain in Play In Editor on Lvl_Rooms as a listen server with a client (TileStates R9, R29,
// R38), without enemy waves: a mechanism without power stands at its door; the client presses the buttons of its puzzle
// (sees the lasers and the lamps), then puts the element in, and its door opens on both machines. In a rendering editor it
// saves Saved/Screenshots/WindowsEditor/TileStatesFlow_Mechanism.png. Restores the play settings and loads Lvl_FirstPerson
// back at the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemFragment.h"
#include "TypicalShooterPlayerController.h"
#include "GameFramework/Pawn.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "PowerGrid/PowerSourceItems.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "UnrealClient.h"

namespace TileStatesFlowTest
{
	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<UWorld> Server;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TWeakObjectPtr<ALevelMechanism> Mechanism;
		TWeakObjectPtr<AArenaPuzzle> Puzzle;
		TWeakObjectPtr<ALevelDoor> Door;
		int32 Seed = 0;
		int32 Beams = 0;
		double NextAction = 0.0;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Client() { return NetPIETest::FindWorld(NM_Client); }

		static ATypicalShooterPlayerController* ClientController()
		{
			UWorld* World = Client();
			return World ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
		}

		/** The server's pawn of the client. */
		APawn* RemotePawn() const
		{
			for (FConstPlayerControllerIterator It = Server->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->IsValid() && !It->Get()->IsLocalController())
				{
					return It->Get()->GetPawn();
				}
			}
			return nullptr;
		}

		/** The client's copy of a server actor (same place). */
		template <typename T>
		static T* OnClient(const T* Actor)
		{
			UWorld* World = Client();
			for (TActorIterator<T> It(World); Actor && World && It; ++It)
			{
				if (It->GetActorLocation().Equals(Actor->GetActorLocation(), 1.f))
				{
					return *It;
				}
			}
			return nullptr;
		}

		/** Once per Period: a step that has to reach the other machine is not repeated every frame. */
		bool IsTime(const double Period)
		{
			const double Now = FPlatformTime::Seconds();
			if (Now < NextAction)
			{
				return false;
			}
			NextAction = Now + Period;
			return true;
		}

		bool TryResolve()
		{
			Server = NetPIETest::FindWorld(NM_ListenServer);
			if (!Server.IsValid() || !ClientController() || !ClientController()->GetPawn())
			{
				return false;
			}
			for (TActorIterator<ALevelRoomsBuilder> It(Server.Get()); It; ++It)
			{
				Builder = *It;
			}
			return Builder.IsValid() && Builder->GetPieces().Num() > 0;
		}

		/** A level of the next seed; true if it has an empty mechanism at a door behind a button puzzle. */
		bool BuildNext()
		{
			FLevelRoomsParams& Rooms = Builder->Rooms;
			Rooms.BypassCount = 3;
			Rooms.Power.BranchShare = Rooms.Power.BypassMechanismShare = Rooms.Power.EmptyShare = Rooms.Power.UnpoweredShare = 1.f;
			Rooms.Puzzles.SecretRoom.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
			Rooms.Puzzles.SecretRoom.WaveChance = Rooms.Puzzles.SecretRoom.BossChance = 0.f;
			if (!Builder->GenerateAndBuild(++Seed))
			{
				return false;
			}
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			for (int32 Index = 0; Index < Layout.Mechanisms.Num(); ++Index)
			{
				const FLevelMechanismSpot& Spot = Layout.Mechanisms[Index];
				AArenaPuzzle* Candidate = Spot.PoweredBy != INDEX_NONE ? Builder->GetPuzzles()[Spot.PoweredBy].Get() : nullptr;
				const bool bButtons = Candidate && Candidate->Triggers.Num() > 0 && Candidate->Triggers[0]->IsA<AArenaButtonTrigger>();
				if (bButtons && Spot.Elevator == INDEX_NONE && Builder->GetDoors()[Spot.Door] && Builder->GetMechanisms()[Index])
				{
					Puzzle = Candidate;
					Mechanism = Builder->GetMechanisms()[Index];
					Door = Builder->GetDoors()[Spot.Door];
					return true;
				}
			}
			return false;
		}

		/** The client's pawn stands before Target (its front is X), looking at it. */
		void PutClientAt(const AActor& Target) const
		{
			APawn* Pawn = RemotePawn();
			APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
			if (!Controller)
			{
				return;
			}
			const FVector Spot = Target.GetActorLocation() + Target.GetActorForwardVector() * 110.f + FVector(0.f, 0.f, 60.f);
			if (FVector::Dist2D(Pawn->GetActorLocation(), Spot) > 60.f)
			{
				Pawn->TeleportTo(Spot, FRotator::ZeroRotator, false, true);
			}
			const FRotator View = (Target.GetActorLocation() - Spot).Rotation();
			Controller->ClientSetRotation(FRotator(View.Pitch, View.Yaw, 0.f));
		}

		/** Both players look at Target from Distance: a screenshot takes whichever viewport draws first. */
		void ShowToAll(const AActor& Target, const float Distance) const
		{
			float Side = -50.f;
			for (FConstPlayerControllerIterator It = Server->GetPlayerControllerIterator(); It; ++It, Side += 100.f)
			{
				APawn* Pawn = It->IsValid() ? It->Get()->GetPawn() : nullptr;
				if (!Pawn)
				{
					continue;
				}
				const FVector Spot = Target.GetActorLocation() + Target.GetActorForwardVector() * Distance + Target.GetActorRightVector() * Side
					+ FVector(0.f, 0.f, 100.f);
				const FRotator View = (Target.GetActorLocation() + FVector(0.f, 0.f, 130.f) - Spot - FVector(0.f, 0.f, 60.f)).Rotation();
				Pawn->TeleportTo(Spot, FRotator(0.f, View.Yaw, 0.f), false, true);
				It->Get()->SetControlRotation(View);
				It->Get()->ClientSetRotation(View);
			}
		}

		/** The client chooses its copy of Target in the interaction list and presses the key. */
		void ClientInteracts(const AActor& Target) const
		{
			ATypicalShooterPlayerController* Controller = ClientController();
			const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
			UInteractionComponent* Interaction = Pawn ? Pawn->FindComponentByClass<UInteractionComponent>() : nullptr;
			const int32 Index = Interaction ? Interaction->GetCandidates().IndexOfByKey(&Target) : INDEX_NONE;
			if (Index != INDEX_NONE)
			{
				Interaction->StepSelection(Index - Interaction->GetSelectedIndex());
				// Protected: the input's way in.
				Controller->ProcessEvent(Controller->FindFunctionChecked(TEXT("PrimaryInteract")), nullptr);
			}
		}

		/** The client presses the buttons not counted yet, one at a time; true once its copies of all are counted. */
		bool PressButtons()
		{
			const ALevelMechanism* Copy = OnClient(Mechanism.Get());
			Beams += Copy && Copy->GetPowerLamps()->GetBeam() ? 1 : 0;
			for (const AArenaPuzzleTrigger* Trigger : Puzzle->Triggers)
			{
				const AArenaPuzzleTrigger* Button = OnClient(Trigger);
				if (Button && Button->IsCounted())
				{
					continue;
				}
				if (!Trigger->IsCounted() && IsTime(0.7))
				{
					PutClientAt(*Trigger);
					if (Button)
					{
						ClientInteracts(*Button);
					}
				}
				return false;
			}
			return true;
		}

		/** The client moves the element from its inventory into the mechanism. */
		void ClientInsertsElement() const
		{
			ATypicalShooterPlayerController* Controller = ClientController();
			UInventoryComponent* Own = Controller && Controller->GetPawn() ? Controller->GetPawn()->FindComponentByClass<UInventoryComponent>() : nullptr;
			const ALevelMechanism* Target = OnClient(Mechanism.Get());
			if (!Own || !Target)
			{
				return;
			}
			const FText Name = GetElement().GetFragmentOfType<FInfo_ItemFragment>()->DisplayName;
			for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Own->GetPlacedItems())
			{
				const FInfo_ItemFragment* Info = Placed.Key && Placed.Key->GetItemManifest() ? Placed.Key->GetItemManifest()->GetFragmentOfType<FInfo_ItemFragment>() : nullptr;
				if (Info && Info->DisplayName.EqualTo(Name))
				{
					Controller->RequestTransferItem(Own, Placed.Key, Target->InventoryComponent, FHhAxialCoord(0, 0));
					return;
				}
			}
		}

		FInventoryItemManifest GetElement() const
		{
			return Mechanism->Resource == EPowerSourceRefill::Battery ? PowerSourceItems::MakeBattery() : PowerSourceItems::MakeSoul();
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FState>& State, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			if (State->bFailed)
			{
				return true;
			}
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			const bool bDone = Condition();
			if (bDone || Now - State->StepStarted > Timeout)
			{
				if (bDone)
				{
					Test->AddInfo(FString::Printf(TEXT("%s (%.1f s)"), *What, Now - State->StepStarted));
				}
				else
				{
					Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				}
				State->bFailed = !bDone;
				State->StepStarted = 0.0;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesFlowTest, "TypicalShooter.TileStates.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FTileStatesFlowTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms")));
	EnemyWavesTestGuard::DisableEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE built the level, a client joined"), 30.0, [State]() { return State->TryResolve(); });
	WaitUntil(this, State, TEXT("A level with an unpowered mechanism behind buttons"), 60.0, [State]() { return State->BuildNext(); });
	WaitUntil(this, State, TEXT("The cleared room makes the puzzle active"), 5.0, [State]()
	{
		if (ALevelArena* Arena = State->Puzzle->Arena; Arena && Arena->GetState() == ELevelArenaState::Idle)
		{
			Arena->StartFight(Arena->Waves);
		}
		return State->Puzzle->GetState() == EArenaPuzzleState::Active;
	});
	WaitUntil(this, State, TEXT("The client sees the mechanism without power, its lamps show the puzzle"), 10.0, [State]()
	{
		State->PutClientAt(*State->Mechanism);
		const ALevelMechanism* Mechanism = FState::OnClient(State->Mechanism.Get());
		const AArenaPuzzle* Puzzle = FState::OnClient(State->Puzzle.Get());
		return Mechanism && Puzzle && Mechanism->GetStates()->GetState() == ETileState::AwaitingPower
			&& Mechanism->GetPowerLamps()->IsShowing(*Puzzle->GetStates());
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		if (!State->bFailed)
		{
			State->ShowToAll(*State->Mechanism, 260.f);
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (!State->bFailed && FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("TileStatesFlow_Mechanism"), true, false);
		}
	}, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.8f));
	WaitUntil(this, State, TEXT("The client presses every button"), 20.0, [State]() { return State->PressButtons(); });
	WaitUntil(this, State, TEXT("The client saw a laser from a button to the mechanism"), 2.0, [State]()
	{
		State->PressButtons();
		return State->Beams > 0;
	});
	WaitUntil(this, State, TEXT("The mechanism can be used on the client, its door is still shut"), 5.0, [State]()
	{
		const ALevelMechanism* Mechanism = FState::OnClient(State->Mechanism.Get());
		return Mechanism && Mechanism->GetStates()->CanUse() && !State->Door->GetStates()->CanUse();
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		const APawn* Pawn = State->bFailed ? nullptr : State->RemotePawn();
		if (UInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr)
		{
			Inventory->AddItem(State->GetElement(), *Inventory->FindFreeLocation());
		}
		return true;
	}));
	WaitUntil(this, State, TEXT("The client puts the element in: the door works on both machines"), 10.0, [State]()
	{
		if (!State->Mechanism->IsPowering() && State->IsTime(1.0))
		{
			State->PutClientAt(*State->Mechanism);
			State->ClientInsertsElement();
		}
		const ALevelDoor* Door = FState::OnClient(State->Door.Get());
		return State->Door->GetStates()->CanUse() && Door && Door->GetStates()->CanUse();
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_FirstPerson")));
	return true;
}

#endif
