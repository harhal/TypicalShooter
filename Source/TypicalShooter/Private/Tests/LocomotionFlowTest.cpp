// End-to-end locomotion check in Play In Editor (Docs/Features/Locomotion.md, iteration 10): real key events
// (UGameViewportClient::InputKey) — Left Shift held sprints forward and widens the view, a shot ends the sprint, L3
// toggles the sprint on the gamepad.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Movement/MovementTags.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "Shooting/AttackTypes.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "TypicalShooterPlayerController.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

namespace LocomotionFlowTest
{
	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		float BaseFieldOfView = 0.f;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<UAbilitySystemComponent> Asc;
		TWeakObjectPtr<UTSCharacterMovementComponent> Movement;
		TWeakObjectPtr<UCameraComponent> Camera;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			Controller = World.IsValid() ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			const ACharacter* Character = Controller.IsValid() ? Cast<ACharacter>(Controller->GetPawn()) : nullptr;
			Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Character);
			Movement = Character ? Cast<UTSCharacterMovementComponent>(Character->GetCharacterMovement()) : nullptr;
			Camera = Character ? Character->FindComponentByClass<UCameraComponent>() : nullptr;
			return Asc.IsValid() && Movement.IsValid() && Camera.IsValid() && SprintSpec();
		}

		const FGameplayAbilitySpec* SprintSpec() const
		{
			return Asc.IsValid() ? Asc->FindAbilitySpecFromInputID(static_cast<int32>(EAttackInputID::Sprint)) : nullptr;
		}

		bool IsSprintAbilityActive() const { return SprintSpec() && SprintSpec()->IsActive(); }
		bool IsSprinting() const { return Movement->IsStateActive(MovementTags::Movement_State_Sprinting); }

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionFlowTest, "TypicalShooter.Locomotion.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLocomotionFlowTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();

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
	auto Key = [&Step, State](const FKey Key, const EInputEvent Event, const float Delay = 0.f)
	{
		Step([State, Key, Event]() { State->SendKey(Key, Event); }, Delay);
	};
	auto Tap = [&Key](const FKey K)
	{
		Key(K, IE_Pressed);
		Key(K, IE_Released, 0.05f);
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->bReady = true;
			State->BaseFieldOfView = State->Camera->FieldOfView;
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a player character with the sprint ability within 15 s."));
			return true;
		}
		return false;
	}));

	// 1. W + Left Shift held: sprinting, faster max speed, wider view.
	Key(EKeys::W, IE_Pressed, 0.5f);
	Key(InputTestKeys::Keyboard(TEXT("IA_Sprint")), IE_Pressed);
	Step([this, State]()
	{
		TestTrue(TEXT("Shift activates the sprint ability"), State->IsSprintAbilityActive());
		TestTrue(TEXT("Sprinting while moving forward"), State->IsSprinting());
		TestTrue(TEXT("Sprint raises the max speed"), State->Movement->GetMaxSpeed() > State->Movement->MaxWalkSpeed);
		TestTrue(FString::Printf(TEXT("View widens (%.1f > %.1f)"), State->Camera->FieldOfView, State->BaseFieldOfView),
			State->Camera->FieldOfView > State->BaseFieldOfView + 2.f);
	}, 0.8f);

	// 2. A shot ends the sprint although Shift is still held.
	Tap(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")));
	Step([this, State]()
	{
		TestFalse(TEXT("The shot cancels the sprint ability"), State->IsSprintAbilityActive());
		TestFalse(TEXT("No sprint after the shot"), State->IsSprinting());
	}, 0.3f);
	Key(InputTestKeys::Keyboard(TEXT("IA_Sprint")), IE_Released);

	// 3. Gamepad L3 toggles the sprint on and off. Shift and L3 share the sprint input: a Shift release in the same
	//    frame would end the sprint L3 just started, so the gamepad part starts a moment later.
	Key(InputTestKeys::Gamepad(TEXT("IA_SprintToggle")), IE_Pressed, 0.3f);
	Key(InputTestKeys::Gamepad(TEXT("IA_SprintToggle")), IE_Released, 0.05f);
	Step([this, State]()
	{
		TestTrue(TEXT("L3 turns the sprint on"), State->IsSprintAbilityActive());
		TestTrue(TEXT("Sprinting after L3"), State->IsSprinting());
	}, 0.5f);
	Tap(InputTestKeys::Gamepad(TEXT("IA_SprintToggle")));
	Step([this, State]()
	{
		TestFalse(TEXT("L3 again turns the sprint off"), State->IsSprintAbilityActive());
		TestFalse(TEXT("No sprint after the second L3"), State->IsSprinting());
	}, 0.3f);
	Key(EKeys::W, IE_Released);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
