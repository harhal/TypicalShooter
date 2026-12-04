// First person weapon aim in Play In Editor (Docs/Features/Locomotion.md, R13): the rifle in the owner's first person
// arms points at the aim point at any look pitch (its Muzzle socket's X axis runs along the barrel), and the left hand
// keeps the body animation's grip relative to the right hand.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/FirstPersonWeaponAim.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/ShotAim.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"

namespace LocomotionFirstPersonAimTest
{
	const FName MuzzleSocket = TEXT("Muzzle");
	const FName RightHand = TEXT("hand_r");
	const FName LeftHand = TEXT("hand_l");
	constexpr float MinAimDistance = 150.f;

	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<ACharacter> Character;
		TWeakObjectPtr<USkeletalMeshComponent> Arms;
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
			Character = Controller.IsValid() ? Cast<ACharacter>(Controller->GetPawn()) : nullptr;
			Weapon = Character.IsValid() ? FindFirstPersonWeapon(*Character) : nullptr;
			Arms = Weapon.IsValid() ? Cast<USkeletalMeshComponent>(Weapon->GetAttachParent()) : nullptr;
			return Arms.IsValid() && Weapon.IsValid();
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

		static FTransform LeftInRight(const USkeletalMeshComponent& Mesh)
		{
			return Mesh.GetSocketTransform(LeftHand).GetRelativeTransform(Mesh.GetSocketTransform(RightHand));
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
			FVector ViewLocation;
			FRotator ViewRotation;
			State->Character->GetActorEyesViewPoint(ViewLocation, ViewRotation);
			const FShotAim Aim = FShotAim::Compute(*State->Character, 10000.f);
			const FVector Target = FirstPersonWeaponAim::AimTarget(ViewLocation, Aim.ViewDirection, Aim.AimPoint, MinAimDistance);
			const FTransform Barrel = State->Weapon->GetSocketTransform(MuzzleSocket);
			const float Error = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(
				Barrel.GetRotation().GetAxisX() | (Target - Barrel.GetLocation()).GetSafeNormal(), -1.f, 1.f)));
			TestTrue(FString::Printf(TEXT("Look pitch %.0f: barrel is %.1f degrees off the aim point"), Pitch, Error), Error < 3.f);

			const USkeletalMeshComponent* Body = State->Character->GetMesh();
			const float GripError = FVector::Dist(FState::LeftInRight(*State->Arms).GetLocation(),
				FState::LeftInRight(*Body).GetLocation());
			TestTrue(FString::Printf(TEXT("Look pitch %.0f: left hand is %.1f cm off the body's grip"), Pitch, GripError), GripError < 2.f);
		}, 0.6f));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
