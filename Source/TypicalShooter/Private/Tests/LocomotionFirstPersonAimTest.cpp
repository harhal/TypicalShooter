// First person aim in Play In Editor (Docs/Features/Locomotion.md): the rifle in the owner's first person arms points
// where the camera looks, at any look pitch (its Muzzle socket's X axis runs along the barrel).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"

namespace LocomotionFirstPersonAimTest
{
	const FName MuzzleSocket = TEXT("Muzzle");

	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<UCameraComponent> Camera;
		TWeakObjectPtr<USkeletalMeshComponent> Weapon;

		bool TryResolve()
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.WorldType == EWorldType::PIE && Context.World())
				{
					Controller = Context.World()->GetFirstPlayerController();
				}
			}
			const ACharacter* Character = Controller.IsValid() ? Cast<ACharacter>(Controller->GetPawn()) : nullptr;
			Camera = Character ? Character->FindComponentByClass<UCameraComponent>() : nullptr;
			Weapon = Character ? FindFirstPersonWeapon(*Character) : nullptr;
			return Camera.IsValid() && Weapon.IsValid();
		}

		static USkeletalMeshComponent* FindFirstPersonWeapon(const ACharacter& Character)
		{
			TInlineComponentArray<USkeletalMeshComponent*> Meshes(&Character);
			for (USkeletalMeshComponent* Mesh : Meshes)
			{
				if (Mesh->FirstPersonPrimitiveType == EFirstPersonPrimitiveType::FirstPerson && Mesh->DoesSocketExist(MuzzleSocket))
				{
					return Mesh;
				}
			}
			return nullptr;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionFirstPersonAimTest, "TypicalShooter.Locomotion.FirstPersonAim",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FLocomotionFirstPersonAimTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionFirstPersonAimTest;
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
			AddError(TEXT("PIE did not provide a player with a first person weapon (Muzzle socket) within 15 s."));
			return true;
		}
		return false;
	}));

	for (const float Pitch : { 0.f, 30.f, -30.f })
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
			const float CameraPitch = State->Camera->GetComponentRotation().Pitch;
			const float BarrelPitch = State->Weapon->GetSocketRotation(MuzzleSocket).Pitch;
			TestTrue(FString::Printf(TEXT("Look pitch %.0f: barrel pitch %.1f follows camera pitch %.1f"), Pitch, BarrelPitch, CameraPitch),
				FMath::Abs(FRotator::NormalizeAxis(BarrelPitch - CameraPitch)) < 10.f);
		}, 0.6f));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	return true;
}

#endif
