// End-to-end check of the boss arena and the key card in Play In Editor on Lvl_Rooms (BossArena R1-R15): a bonus lift does not
// leave without the card, the level's boss waits on its arena, his key card is picked up with E and seen in the HUD, then the
// same lift leaves for the next level, where the team has no card.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InteractionComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Run/RunDefinition.h"
#include "Tests/InputTestKeys.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"
#include "UI/Slate/KeyCardIcon.h"
#include "UI/Widget/KeyCardWidget.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"

namespace BossArenaFlowTest
{
	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		/** The bonus lift the player leaves on. */
		TWeakObjectPtr<ALevelExit> Exit;
		double StepStarted = 0.0;
		int32 Polls = 0;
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
			return Player.IsValid() && Builder.IsValid() && Builder->GetPieces().Num() > 0 && Builder->GetExits().Num() > 1;
		}

		ALevelKeyCard* GetCard() const
		{
			return Builder->GetKeyCard();
		}

		/** The first bonus lift that leads somewhere. */
		bool PickExit()
		{
			for (int32 Index = 1; Index < Builder->GetExits().Num() && !Exit.IsValid(); ++Index)
			{
				ALevelExit* Candidate = Builder->GetExits()[Index];
				Exit = Candidate && Candidate->GetStates()->GetState() != ETileState::Broken ? Candidate : nullptr;
			}
			return Exit.IsValid();
		}

		bool StandBeforeExit() const
		{
			const FRotator Facing(0.f, Exit->GetActorRotation().Yaw, 0.f);
			Controller->SetControlRotation(Facing);
			return Player->TeleportTo(Exit->GetActorLocation() - Facing.Vector() * 250.f + FVector(0.f, 0.f, 100.f), Facing);
		}

		/** In the boss's arena, on the first cell with room for the player. */
		bool EnterBossArena() const
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			return Layout.Blocks[Layout.BossArena].Cells.ContainsByPredicate([this](const FLevelCell& Cell)
			{
				return Player->TeleportTo(Builder->GetGeometry().GetCellLocation(Cell) + FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator);
			});
		}

		/** Beside the card, looking at it. */
		bool StandBeforeCard() const
		{
			const FVector Card = GetCard()->GetActorLocation();
			for (const float Yaw : {0.f, 60.f, 120.f, 180.f, 240.f, 300.f})
			{
				const FVector Side = FRotator(0.f, Yaw, 0.f).Vector();
				if (Player->TeleportTo(Card + Side * 120.f + FVector(0.f, 0.f, 100.f), (-Side).Rotation()))
				{
					Controller->SetControlRotation((Card - Player->GetPawnViewLocation()).Rotation());
					return true;
				}
			}
			return false;
		}

		TArray<AEnemyCharacter*> GetEnemies() const
		{
			TArray<AEnemyCharacter*> Enemies;
			for (TActorIterator<AEnemyCharacter> It(World.Get()); It; ++It)
			{
				Enemies.Add(*It);
			}
			return Enemies;
		}

		/** One poll of a player who presses E at Target, picking it in the list with the wheel if something else is nearer. */
		void Use(const AActor* Target)
		{
			UInteractionComponent* Interaction = CastChecked<ATypicalShooterCharacter>(Player.Get())->GetInteractionComponent();
			if (Interaction->GetSelectedCandidate() != Target)
			{
				if (++Polls % 10 == 0)
				{
					Interaction->StepSelection(1);
				}
				return;
			}
			UGameViewportClient* Viewport = World->GetGameViewport();
			for (const EInputEvent Event : {IE_Pressed, IE_Released})
			{
				Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
					InputTestKeys::Keyboard(TEXT("IA_Interact")), Event, FPlatformTime::Cycles64()));
			}
		}

		bool IsSelected(const AActor* Target) const
		{
			return CastChecked<ATypicalShooterCharacter>(Player.Get())->GetInteractionComponent()->GetSelectedCandidate() == Target;
		}

		/** The icon in the HUD of this world is seen. */
		bool IsCardInHud() const
		{
			for (TObjectIterator<UKeyCardWidget> It; It; ++It)
			{
				const TSharedPtr<SWidget> Icon = It->GetWorld() == World.Get() ? It->GetCachedWidget() : nullptr;
				if (Icon && StaticCastSharedPtr<SKeyCardIcon>(Icon)->IsShown())
				{
					return true;
				}
			}
			return false;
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
			if (!bDone && Now - State->StepStarted <= Timeout)
			{
				return false;
			}
			if (!bDone)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s"), Timeout, *What));
				State->bFailed = true;
			}
			State->StepStarted = 0.0;
			return true;
		}));
	}

	/** In a rendering editor: Saved/Screenshots/WindowsEditor/<Name>.png. */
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

	void AddLeaveInVain(FAutomationTestBase* Test, const TSharedRef<FState>& State)
	{
		WaitUntil(Test, State, TEXT("A bonus lift leads on"), 1.0, [State]() { return State->PickExit(); });
		WaitUntil(Test, State, TEXT("The player stands in the bonus lift"), 1.0, [State]() { return State->StandBeforeExit(); });
		WaitUntil(Test, State, TEXT("The exit is in the interaction list"), 3.0, [State]()
		{
			State->Use(State->Exit.Get());
			return State->IsSelected(State->Exit.Get());
		});
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
		WaitUntil(Test, State, TEXT("Without the card the lift stays and asks for power, no icon in the HUD"), 1.0, [State]()
		{
			return State->Builder->GetLevelNumber() == 0 && State->Exit.IsValid() && !State->Exit->IsWaiting()
				&& State->Exit->GetStates()->GetState() == ETileState::AwaitingPower && !State->IsCardInHud();
		});
	}

	/** A run whose first level has bonus lifts: where none fits a level has fewer, down to none (LevelRooms), so a random run is no scenario. */
	constexpr int32 RunSeedWithBonusLift = 6659;

	/** Starts PIE on Lvl_Rooms with this run; the editor's copy of the builder keeps its own seed. */
	void StartRun(const int32 RunSeed)
	{
		const auto SetSeed = [](const int32 Seed)
		{
			ALevelRoomsBuilder* Edited = *TActorIterator<ALevelRoomsBuilder>(GEditor->GetEditorWorldContext().World());
			const int32 Before = Edited->Seed;
			Edited->Seed = Seed;
			return Before;
		};
		const TSharedRef<int32> Own = MakeShared<int32>(0);
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TestMaps::Rooms));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]() { *Own = SetSeed(RunSeed); return true; }));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=]()
		{
			if (!PIETestWorld::FindAuthority())
			{
				return false;
			}
			SetSeed(*Own);
			return true;
		}));
	}

	void AddBeatBoss(FAutomationTestBase* Test, const TSharedRef<FState>& State)
	{
		WaitUntil(Test, State, TEXT("The player is in the boss arena"), 1.0, [State]() { return State->EnterBossArena(); });
		WaitUntil(Test, State, TEXT("The level's boss comes, alone"), 10.0, [State]()
		{
			const TArray<AEnemyCharacter*> Enemies = State->GetEnemies();
			return Enemies.Num() == 1 && Enemies[0]->GetClass() == State->Builder->Run->Levels[0].BossClass.Get();
		});
		WaitUntil(Test, State, TEXT("He wears the key card"), 5.0, [State]()
		{
			const ALevelKeyCard* Card = State->GetCard();
			return Card && Card->GetCardState() == ELevelKeyCardState::OnBoss && Card->GetAttachParentActor() == State->GetEnemies()[0] && !Card->IsHidden();
		});
		WaitUntil(Test, State, TEXT("The boss is gone"), 1.0, [State]()
		{
			for (AEnemyCharacter* Enemy : State->GetEnemies())
			{
				Enemy->Destroy();
			}
			return true;
		});
		WaitUntil(Test, State, TEXT("The key card lies on the arena"), 5.0, [State]()
		{
			return State->GetCard() && State->GetCard()->GetCardState() == ELevelKeyCardState::Lying;
		});
		WaitUntil(Test, State, TEXT("The player stands at the card"), 1.0, [State]() { return State->StandBeforeCard(); });
		Screenshot(State, TEXT("BossArenaFlow_Card"));
		WaitUntil(Test, State, TEXT("E takes it"), 5.0, [State]()
		{
			State->Use(State->GetCard());
			return State->GetCard()->IsTaken();
		});
		WaitUntil(Test, State, TEXT("The HUD shows it, the lift is ready"), 1.0, [State]() { return State->IsCardInHud() && State->Exit->IsOpen(); });
		Screenshot(State, TEXT("BossArenaFlow_Taken"));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaFlowTest, "TypicalShooter.BossArena.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FBossArenaFlowTest::RunTest(const FString& Parameters)
{
	using namespace BossArenaFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	StartRun(RunSeedWithBonusLift);
	WaitUntil(this, State, TEXT("PIE built the level with a bonus lift"), 20.0, [State]() { return State->TryResolve(); });
	AddLeaveInVain(this, State);
	AddBeatBoss(this, State);
	WaitUntil(this, State, TEXT("The player is back in the bonus lift"), 1.0, [State]() { return State->StandBeforeExit(); });
	WaitUntil(this, State, TEXT("E: the lift leaves for the next level"), 15.0, [State]()
	{
		if (State->Builder->GetLevelNumber() == 0 && State->Exit.IsValid())
		{
			State->Use(State->Exit.Get());
		}
		return State->Builder->GetLevelNumber() == 1;
	});
	WaitUntil(this, State, TEXT("The same pawn on the new level, without a card"), 5.0, [State]()
	{
		return State->Controller->GetPawn() == State->Player.Get() && !State->IsCardInHud() && !State->GetCard();
	});
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	PlayerMortalityTestGuard::RestoreMortality();
	return true;
}

#endif
