// Shots leave the first person weapon's muzzle (Docs/Features/Locomotion.md, R13), and the server agrees: in a listen
// server PIE with a client, the client's shot origin is where its first person muzzle is drawn on screen, and the
// server's shot origin for that pawn is the same point relative to the view. The play settings are switched for the
// test and restored afterwards.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Shooting/ShotAim.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "TypicalShooterCharacter.h"

namespace ShootingMuzzleFlowTest
{
	struct FPlaySettings
	{
		EPlayNetMode NetMode = PIE_Standalone;
		int32 Clients = 1;
		bool bOneProcess = true;

		static FPlaySettings Read()
		{
			const ULevelEditorPlaySettings* Settings = GetDefault<ULevelEditorPlaySettings>();
			FPlaySettings Result;
			Settings->GetPlayNetMode(Result.NetMode);
			Settings->GetPlayNumberOfClients(Result.Clients);
			Settings->GetRunUnderOneProcess(Result.bOneProcess);
			return Result;
		}

		void Apply() const
		{
			ULevelEditorPlaySettings* Settings = GetMutableDefault<ULevelEditorPlaySettings>();
			Settings->SetPlayNetMode(NetMode);
			Settings->SetPlayNumberOfClients(Clients);
			Settings->SetRunUnderOneProcess(bOneProcess);
		}
	};

	struct FState
	{
		FPlaySettings Saved;
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<APlayerController> ClientController;
		TWeakObjectPtr<ATypicalShooterCharacter> ClientPawn;
		TWeakObjectPtr<ATypicalShooterCharacter> ServerPawn;

		bool TryResolve()
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.WorldType == EWorldType::PIE ? Context.World() : nullptr;
				if (World && World->GetNetMode() == NM_Client)
				{
					ClientController = World->GetFirstPlayerController();
					ClientPawn = ClientController.IsValid() ? Cast<ATypicalShooterCharacter>(ClientController->GetPawn()) : nullptr;
				}
				else if (World && World->GetNetMode() == NM_ListenServer)
				{
					for (ATypicalShooterCharacter* Pawn : TActorRange<ATypicalShooterCharacter>(World))
					{
						ServerPawn = Pawn->GetController() && !Pawn->IsLocallyControlled() ? Pawn : ServerPawn.Get();
					}
				}
			}
			return ClientPawn.IsValid() && ServerPawn.IsValid() && FindWeapon(*ClientPawn) && FindWeapon(*ServerPawn);
		}

		static const USceneComponent* FindWeapon(const ATypicalShooterCharacter& Pawn)
		{
			for (const USceneComponent* Child : Pawn.GetFirstPersonMesh()->GetAttachChildren())
			{
				if (Child && Child->DoesSocketExist(FShotAim::MuzzleTag))
				{
					return Child;
				}
			}
			return nullptr;
		}

		/** Shot origin in the pawn's view frame. */
		static FVector MuzzleInView(const ATypicalShooterCharacter& Pawn)
		{
			FVector EyeLocation;
			FRotator EyeRotation;
			Pawn.GetActorEyesViewPoint(EyeLocation, EyeRotation);
			return FTransform(EyeRotation, EyeLocation).InverseTransformPosition(FShotAim::Compute(Pawn, 10000.f).Muzzle);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingMuzzleFlowTest, "TypicalShooter.Shooting.MuzzleFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingMuzzleFlowTest::RunTest(const FString& Parameters)
{
	using namespace ShootingMuzzleFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = FPlaySettings::Read();
	FPlaySettings{ PIE_ListenServer, 2, true }.Apply();
	// Logged by every networked PIE of this project, unrelated to the muzzle (a TMap in replicated data, still to fix).
	AddExpectedError(TEXT("Replicated TMaps are not supported"), EAutomationExpectedErrorFlags::Contains, 0);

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
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("Listen server PIE did not provide a client pawn holding a first person weapon within 20 s."));
			return true;
		}
		return false;
	}));

	for (const float Pitch : { 0.f, 25.f, -25.f })
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Pitch]()
		{
			if (State->bReady)
			{
				State->ClientController->SetControlRotation(FRotator(Pitch, State->ClientController->GetControlRotation().Yaw, 0.f));
			}
		}, 0.1f));
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State, Pitch]()
		{
			if (!State->bReady)
			{
				return;
			}
			// Client: the shot starts where the first person muzzle is drawn (first person FOV of the rendered view).
			const ATypicalShooterCharacter& Client = *State->ClientPawn;
			const FMinimalViewInfo View = State->ClientController->PlayerCameraManager->GetCameraCacheView();
			const FVector Drawn = View.TransformWorldToFirstPerson(
				FState::FindWeapon(Client)->GetSocketLocation(FShotAim::MuzzleTag), true);
			const float ScreenError = FVector::Dist(FShotAim::Compute(Client, 10000.f).Muzzle, Drawn);
			TestTrue(FString::Printf(TEXT("Pitch %.0f: client shot origin is %.1f cm off the drawn muzzle"), Pitch, ScreenError),
				ScreenError < 1.f);

			// Server: the same pawn's shot origin, relative to its view. An idle client sends its new control rotation
			// late, so the server's arms need a while to follow the turn (hence the 3 s wait).
			const FVector ClientMuzzle = FState::MuzzleInView(Client);
			const FVector ServerMuzzle = FState::MuzzleInView(*State->ServerPawn);
			TestTrue(FString::Printf(TEXT("Pitch %.0f: server shot origin %s is %.1f cm off the client's %s (view space)"), Pitch,
				*ServerMuzzle.ToCompactString(), FVector::Dist(ServerMuzzle, ClientMuzzle), *ClientMuzzle.ToCompactString()),
				FVector::Dist(ServerMuzzle, ClientMuzzle) < 2.f);
		}, 3.f));
	}
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
