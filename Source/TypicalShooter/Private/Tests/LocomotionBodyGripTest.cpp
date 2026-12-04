// The body's left hand holds the held weapon's fore grip in Play In Editor (Docs/Features/Locomotion.md, R11): the
// palm (HandGrip_L socket of the body, mirror of HandGrip_R that holds the weapon) stays on the weapon's left hand grip
// socket at any look pitch. The first person arms copy this grip.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/FirstPersonWeaponAim.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"

namespace LocomotionBodyGripTest
{
	const FName WeaponGrip = TEXT("GripPoint_002");
	const FName PalmSocket = TEXT("HandGrip_L");

	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<ACharacter> Character;
		TWeakObjectPtr<const USceneComponent> Weapon;

		bool TryResolve()
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::PIE && Context.World())
				{
					Controller = Context.World()->GetFirstPlayerController();
				}
			}
			Character = Controller.IsValid() ? Cast<ACharacter>(Controller->GetPawn()) : nullptr;
			Weapon = Character.IsValid() ? FirstPersonWeaponAim::FindHeldWeapon(*Character->GetMesh(), WeaponGrip) : nullptr;
			return Weapon.IsValid();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionBodyGripTest, "TypicalShooter.Locomotion.Body.LeftHandOnGrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLocomotionBodyGripTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionBodyGripTest;
	const TSharedRef<FState> State = MakeShared<FState>();

	EnemyWavesTestGuard::DisableEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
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
			AddError(TEXT("PIE did not provide a player whose body holds a weapon with a GripPoint_002 socket within 15 s."));
			return true;
		}
		return false;
	}));

	for (const float Pitch : { 0.f, 35.f, -35.f })
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Pitch]()
		{
			if (State->bReady)
			{
				State->Controller->SetControlRotation(FRotator(Pitch, State->Controller->GetControlRotation().Yaw, 0.f));
			}
		}, 0.1f));
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State, Pitch]()
		{
			if (!State->bReady)
			{
				return;
			}
			const FVector Palm = State->Character->GetMesh()->GetSocketLocation(PalmSocket);
			const FVector Grip = State->Weapon->GetSocketLocation(WeaponGrip);
			TestTrue(FString::Printf(TEXT("Look pitch %.0f: the body's left palm is %.1f cm off the weapon's fore grip"), Pitch,
				FVector::Dist(Palm, Grip)), FVector::Dist(Palm, Grip) < 3.f);
		}, 0.6f));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
