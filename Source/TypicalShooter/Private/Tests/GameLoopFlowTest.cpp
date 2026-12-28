// End-to-end check of the game loop in Play In Editor (GameLoop iteration 12): PIE starts in Lvl_Lobby (no starting
// items, the inventory stays shut), E at the contracts board shows the main contract and right mouse closes it, the
// run lift takes the player to Lvl_Rooms with a run seed (the starting items are back), clocking out from the pause
// menu (gamepad Menu, Down to Clock out, Enter, Enter) ends the run and the player is back in the lobby after
// RunEndDelay. In a rendering editor it saves Saved/Screenshots/WindowsEditor/GameLoopFlow_Lobby.png,
// GameLoopFlow_Station.png, GameLoopFlow_Menu.png and GameLoopFlow_RunEnd.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/GameLoopRules.h"
#include "GameLoop/LobbyRunLift.h"
#include "GameLoop/LobbyStation.h"
#include "GameLoop/LobbyStationScreenComponent.h"
#include "GameLoop/PauseMenuComponent.h"
#include "GameLoop/RunOutcomeNoticeComponent.h"
#include "GameLoop/RunSession.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/PIETestWorld.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Slate/StationScreen.h"
#include "UI/Widget/CrosshairWidget.h"
#include "UI/Widget/HealthCounterWidget.h"
#include "Animation/FirstPersonWeaponAim.h"
#include "Components/SkeletalMeshComponent.h"
#include "Shooting/ShotAim.h"
#include "TypicalShooterCharacter.h"
#include "UI/Widget/InteractionListWidget.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"
#include "Tests/InputTestKeys.h"
#include "Story/StorySettings.h"
#include "Tests/StoryTestFixture.h"
#include "Tests/TestMaps.h"

namespace GameLoopFlowTest
{

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALobbyStation> Board;
		double StepStarted = 0.0;
		bool bFailed = false;

		bool Resolve()
		{
			World = PIETestWorld::FindAuthority();
			if (!World.IsValid())
			{
				return false;
			}
			PIETestWorld::RemoveOtherPlayerPawns(*World);
			Controller = World->GetFirstPlayerController();
			Player = Controller.IsValid() ? Controller->GetPawn() : nullptr;
			return Player.IsValid() && Player->HasActorBegunPlay();
		}

		bool InLobby()
		{
			return Resolve() && GameLoopRules::IsLobby(World.Get());
		}

		int32 CountItems() const
		{
			const UInventoryComponent* Inventory = Player.IsValid() ? Player->FindComponentByClass<UInventoryComponent>() : nullptr;
			return Inventory ? Inventory->GetPlacedItems().Num() : INDEX_NONE;
		}

		template <typename T>
		T* FindActor() const
		{
			for (TActorIterator<T> It(World.Get()); It; ++It)
			{
				return *It;
			}
			return nullptr;
		}

		bool FindBoard()
		{
			for (TActorIterator<ALobbyStation> It(World.Get()); It; ++It)
			{
				if (It->Kind == ELobbyStationKind::Contracts)
				{
					Board = *It;
				}
			}
			return Board.IsValid();
		}

		/** The player 2 m in front of the board, looking at it. */
		bool StandBeforeBoard() const
		{
			const FVector Forward = Board->GetActorForwardVector().GetSafeNormal2D();
			const FVector Spot = Board->GetActorLocation() + Forward * 200.f + FVector(0.f, 0.f, 50.f);
			const FRotator Facing = (-Forward).Rotation();
			Controller->SetControlRotation(Facing);
			return Player->TeleportTo(Spot, Facing);
		}

		ULobbyStationScreenComponent* GetStationScreen() const { return ULobbyStationScreenComponent::Find(Controller.Get()); }

		void Press(const FKey& Key) const
		{
			UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr;
			if (ViewportClient)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, IE_Pressed, FPlatformTime::Cycles64()));
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, IE_Released, FPlatformTime::Cycles64()));
			}
		}

		/** A key held down over a frame (axes ignore a press released in the same frame); every call either presses
		 *  Key or releases the key pressed before. */
		void TapOverFrames(const FKey& Key)
		{
			UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr;
			if (!ViewportClient)
			{
				return;
			}
			const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
			const bool bRelease = HeldKey.IsValid();
			const FKey Sent = bRelease ? HeldKey : Key;
			ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Sent, bRelease ? IE_Released : IE_Pressed, FPlatformTime::Cycles64()));
			HeldKey = bRelease ? FKey() : Key;
		}

		FKey HeldKey;

		/** Widgets of class T of this world that are not collapsed / hidden. */
		template <typename T>
		int32 CountVisible() const
		{
			int32 Count = 0;
			for (TObjectIterator<T> It; It; ++It)
			{
				if (It->GetWorld() == World.Get() && It->IsVisible())
				{
					++Count;
				}
			}
			return Count;
		}

		/** A held weapon model hangs on the player's first person arms. */
		bool HoldsWeapon() const
		{
			const ATypicalShooterCharacter* Character = Cast<ATypicalShooterCharacter>(Player.Get());
			const USkeletalMeshComponent* Arms = Character ? Character->GetFirstPersonMesh() : nullptr;
			return Arms && FirstPersonWeaponAim::FindHeldWeapon(*Arms, FShotAim::GetMuzzleTag()) != nullptr;
		}

		/** The player's first person arms are drawn. */
		bool ShowsArms() const
		{
			const ATypicalShooterCharacter* Character = Cast<ATypicalShooterCharacter>(Player.Get());
			const USkeletalMeshComponent* Arms = Character ? Character->GetFirstPersonMesh() : nullptr;
			return Arms && Arms->IsVisible();
		}

		/** The HUD's interaction list shows some target. */
		bool ListsTargets() const
		{
			for (TObjectIterator<UInteractionListWidget> It; It; ++It)
			{
				if (It->GetWorld() == World.Get() && It->ShowsTargets())
				{
					return true;
				}
			}
			return false;
		}

		bool InRun()
		{
			if (!Resolve() || GameLoopRules::IsLobby(World.Get()))
			{
				return false;
			}
			const ALevelRoomsBuilder* Builder = FindActor<ALevelRoomsBuilder>();
			return Builder && Builder->Run && Builder->GetRunLevelNumber() == 1 && Builder->GetPieces().Num() > 0;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopFlowTest, "TypicalShooter.GameLoop.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FGameLoopFlowTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopFlowTest;
	if (!TestEqual(TEXT("Lvl_Lobby is the lobby"), GetDefault<UGameLoopSettings>()->GetLobbyURL(),
		FString(TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Lobby"))))
	{
		return false;
	}
	const TSharedRef<FState> State = MakeShared<FState>();
	// The story has begun: no comic in the lobby.
	StoryTest::UseSave({GetDefault<UStorySettings>()->LobbyEvent});
	ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TestMaps::Lobby));
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));

	WaitUntil(this, State, TEXT("PIE starts in the lobby"), 20.0, [State]() { return State->InLobby(); });
	WaitUntil(this, State, TEXT("No starting items in the lobby"), 1.0, [State]() { return State->CountItems() == 0; });
	WaitUntil(this, State, TEXT("The lobby has its contracts board and run lift"), 1.0, [State]()
	{
		return State->FindBoard() && State->FindActor<ALobbyRunLift>() != nullptr;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(1.f));
	Screenshot(State, TEXT("GameLoopFlow_Lobby"));

	WaitUntil(this, State, TEXT("Empty hands and no combat HUD in the lobby"), 2.0, [State]()
	{
		return State->Resolve() && !State->HoldsWeapon() && !State->ShowsArms() && State->CountVisible<UCrosshairWidget>() == 0
			&& State->CountVisible<UHealthCounterWidget>() == 0;
	});
	WaitUntil(this, State, TEXT("Tab keeps the inventory shut in the lobby"), 1.0, [State]()
	{
		State->Press(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
		const ATypicalShooterPlayerController* Controller = Cast<ATypicalShooterPlayerController>(State->Controller.Get());
		return Controller && !Controller->IsInventoryOpened();
	});
	WaitUntil(this, State, TEXT("The player stands before the contracts board"), 1.0, [State]() { return State->StandBeforeBoard(); });
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	WaitUntil(this, State, TEXT("E opens the board: the main contract"), 3.0, [State]()
	{
		const ULobbyStationScreenComponent* Screens = State->GetStationScreen();
		if (Screens && !Screens->IsOpen())
		{
			State->Press(InputTestKeys::Keyboard(TEXT("IA_Interact")));
		}
		const TSharedPtr<SStationScreen> Screen = Screens ? Screens->GetScreen() : nullptr;
		return Screen.IsValid() && Screen->GetLines().ContainsByPredicate([](const FText& Line)
		{
			return Line.EqualTo(StationScreenTexts::MainContract());
		});
	});
	WaitUntil(this, State, TEXT("The board holds the player: still, cursor, no crosshair or target list"), 1.0, [State]()
	{
		const ATypicalShooterPlayerController* Shooter = Cast<ATypicalShooterPlayerController>(State->Controller.Get());
		return Shooter && Shooter->IsScreenOpen() && Shooter->IsMoveInputIgnored() && Shooter->IsLookInputIgnored()
			&& Shooter->ShouldShowMouseCursor() && State->CountVisible<UCrosshairWidget>() == 0 && !State->ListsTargets();
	});
	Screenshot(State, TEXT("GameLoopFlow_Station"));
	WaitUntil(this, State, TEXT("Right mouse closes the board"), 1.0, [State]()
	{
		State->Press(EKeys::RightMouseButton);
		return !State->GetStationScreen()->IsOpen();
	});
	WaitUntil(this, State, TEXT("Closed: the crosshair and the target list are back"), 1.0, [State]()
	{
		const ATypicalShooterPlayerController* Shooter = Cast<ATypicalShooterPlayerController>(State->Controller.Get());
		// The list fills only where widgets tick (not under -NullRHI).
		return Shooter && !Shooter->IsScreenOpen() && !Shooter->IsMoveInputIgnored() && !Shooter->ShouldShowMouseCursor()
			&& (State->ListsTargets() || !FApp::CanEverRender());
	});

	WaitUntil(this, State, TEXT("The player steps into the run lift"), 1.0, [State]()
	{
		const ALobbyRunLift* Lift = State->FindActor<ALobbyRunLift>();
		return Lift && State->Player->TeleportTo(Lift->GetActorLocation(), State->Player->GetActorRotation());
	});
	WaitUntil(this, State, TEXT("The lift takes the player to the run's first level"), 30.0, [State]() { return State->InRun(); });
	WaitUntil(this, State, TEXT("A run seed from the lift's travel"), 1.0, [State]()
	{
		const ALevelRoomsBuilder* Builder = State->FindActor<ALevelRoomsBuilder>();
		return Builder && Builder->GetRunSeed() != 0;
	});
	WaitUntil(this, State, TEXT("The starting items are back in the run"), 3.0, [State]() { return State->CountItems() > 0; });
	WaitUntil(this, State, TEXT("A weapon in hand and the combat HUD in the run"), 2.0, [State]()
	{
		return State->HoldsWeapon() && State->ShowsArms() && State->CountVisible<UCrosshairWidget>() > 0 && State->CountVisible<UHealthCounterWidget>() > 0;
	});

	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f));
	// Plain Esc is the editor's Stop in PIE (Shift+Esc reaches the game, but the test can't hold Shift): gamepad Menu.
	WaitUntil(this, State, TEXT("Menu opens the pause menu with clock out"), 2.0, [State]()
	{
		const UPauseMenuComponent* Menu = UPauseMenuComponent::Find(State->Controller.Get());
		if (Menu && !Menu->IsOpen())
		{
			State->Press(InputTestKeys::Gamepad(TEXT("IA_PauseMenu")));
		}
		return Menu && Menu->IsOpen() && Menu->GetState().Items.Contains(EPauseMenuItem::ClockOut);
	});
	Screenshot(State, TEXT("GameLoopFlow_Menu"));
	WaitUntil(this, State, TEXT("Down to clock out, Enter, Enter: the player clocks out"), 3.0, [State]()
	{
		const UPauseMenuComponent* Menu = UPauseMenuComponent::Find(State->Controller.Get());
		if (Menu && (Menu->IsOpen() || State->HeldKey.IsValid()))
		{
			const bool bOnClockOut = Menu->GetState().Page == EPauseMenuPage::ConfirmClockOut
				|| Menu->GetState().GetSelectedItem() == EPauseMenuItem::ClockOut;
			State->TapOverFrames(bOnClockOut ? EKeys::Enter : EKeys::Down);
		}
		const URunSession* Session = State->World.IsValid() ? State->World->GetSubsystem<URunSession>() : nullptr;
		return Session && Session->GetOutcome() == ERunOutcome::Lost;
	});
	WaitUntil(this, State, TEXT("The run end screen shows the extended contract terms"), 2.0, [State]()
	{
		const URunOutcomeNoticeComponent* Notice = URunOutcomeNoticeComponent::Find(State->Controller.Get());
		return Notice && Notice->GetOutcome() == ERunOutcome::Lost && Notice->IsScreenShown();
	});
	Screenshot(State, TEXT("GameLoopFlow_RunEnd"));
	WaitUntil(this, State, TEXT("Back in the lobby after RunEndDelay"), 30.0, [State]() { return State->InLobby(); });
	WaitUntil(this, State, TEXT("No starting items in the lobby again"), 2.0, [State]() { return State->CountItems() == 0; });

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([]() { StoryTest::RestoreSave(); return true; }));
	return true;
}

#endif
