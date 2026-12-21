// Play In Editor check of choosing an interaction target (Docs/Features/Interaction.md, R3-R4): with two containers in
// reach, D-pad down / mouse wheel step the selection while the inventory is closed (ignored while it is open) and E
// opens the selected container. Keys go through UGameViewportClient::InputKey (Enhanced Input mappings exercised).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InteractionComponent.h"
#include "ItemsContainer.h"
#include "TypicalShooterCharacter.h"
#include "TypicalShooterPlayerController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

namespace InteractionFlowTest
{
	struct FFlowState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<AItemsContainer> First;
		TWeakObjectPtr<AItemsContainer> Second;
		FVector SecondLocation = FVector::ZeroVector;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			Controller = World.IsValid() ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			if (!Controller.IsValid() || !Cast<ATypicalShooterCharacter>(Controller->GetPawn()))
			{
				return false;
			}
			TArray<AItemsContainer*> Containers;
			for (TActorIterator<AItemsContainer> It(World.Get()); It; ++It)
			{
				Containers.Add(*It);
			}
			if (Containers.Num() < 2)
			{
				return false;
			}
			First = Containers[0];
			Second = Containers[1];
			return true;
		}

		UInteractionComponent* Interaction() const
		{
			const ATypicalShooterCharacter* Character = Controller.IsValid() ? Cast<ATypicalShooterCharacter>(Controller->GetPawn()) : nullptr;
			return Character ? Character->GetInteractionComponent() : nullptr;
		}

		AActor* Selected() const { return Interaction() ? Interaction()->GetSelectedCandidate() : nullptr; }
		int32 SelectedIndex() const { return Interaction() ? Interaction()->GetSelectedIndex() : INDEX_NONE; }
		int32 NumCandidates() const { return Interaction() ? Interaction()->GetCandidates().Num() : 0; }

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr;
			if (ViewportClient)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionFlowTest, "TypicalShooter.Interaction.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInteractionFlowTest::RunTest(const FString& Parameters)
{
	const TSharedRef<InteractionFlowTest::FFlowState> State = MakeShared<InteractionFlowTest::FFlowState>();

	auto Step = [State](TFunction<void()> Fn, const float Delay = 0.3f)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Fn = MoveTemp(Fn)]()
		{
			if (State->bReady)
			{
				Fn();
			}
		}, Delay));
	};
	auto Tap = [&Step, State](const FKey Key)
	{
		Step([State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.0f);
		Step([State, Key]() { State->SendKey(Key, IE_Released); }, 0.1f);
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->bReady = true;
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide the player character and two AItemsContainer within 15 s."));
			return true;
		}
		return false;
	}));

	// Put the second container next to the first and stand between them.
	Step([State]()
	{
		const FVector Base = State->First->GetActorLocation();
		State->SecondLocation = State->Second->GetActorLocation();
		State->Second->SetActorLocation(Base + FVector(0.f, 80.f, 0.f));
		APawn* Pawn = State->Controller->GetPawn();
		Pawn->TeleportTo(Base + FVector(-60.f, 40.f, 50.f), Pawn->GetActorRotation());
	}, 0.5f);
	Step([this, State]()
	{
		TestEqual(TEXT("Both containers are candidates"), State->NumCandidates(), 2);
		TestEqual(TEXT("The first candidate is selected"), State->SelectedIndex(), 0);
	}, 0.5f);

	// D-pad down selects the second candidate, mouse wheel up goes back, wheel down again.
	TSharedRef<TWeakObjectPtr<AActor>> Chosen = MakeShared<TWeakObjectPtr<AActor>>();
	Tap(EKeys::Gamepad_DPad_Down);
	Step([this, State]() { TestEqual(TEXT("D-pad down selects the next candidate"), State->SelectedIndex(), 1); });
	Tap(EKeys::MouseScrollUp);
	Step([this, State]() { TestEqual(TEXT("Wheel up selects the previous candidate"), State->SelectedIndex(), 0); });
	Tap(EKeys::MouseScrollDown);
	Step([this, State, Chosen]()
	{
		TestEqual(TEXT("Wheel down selects the next candidate"), State->SelectedIndex(), 1);
		*Chosen = State->Selected();
	});

	// While the inventory is open the selection does not move.
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Tap(EKeys::MouseScrollUp);
	Tap(EKeys::Gamepad_DPad_Up);
	Step([this, State, Chosen]()
	{
		TestTrue(TEXT("Inventory opened"), State->Controller->IsInventoryOpened());
		TestEqual(TEXT("Selection unchanged while the inventory is open"), State->Selected(), Chosen->Get());
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));

	// E opens the selected container, not the nearest one.
	Tap(InputTestKeys::Keyboard(TEXT("IA_Interact")));
	Step([this, State, Chosen]()
	{
		TestTrue(TEXT("E opens a container"), State->Controller->GetOpenedItemsContainer() != nullptr);
		TestEqual(TEXT("E opens the selected container"), static_cast<AActor*>(State->Controller->GetOpenedItemsContainer()), Chosen->Get());
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));

	Step([State]() { State->Second->SetActorLocation(State->SecondLocation); }, 0.0f);
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
