// A client's fire button reaches the server-only attack (Docs/Features/Shooting.md): in a listen server PIE the client
// holds the fire input, the server fires, and after the release the server stops firing. The
// play settings are switched for the test and restored afterwards.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/AttackInputComponent.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "TypicalShooterCharacter.h"

namespace ShootingClientFireTest
{
	struct FState
	{
		NetPIETest::FPlaySettings Saved;
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> ClientWorld;
		TWeakObjectPtr<UWorld> ServerWorld;
		TWeakObjectPtr<UAbilitySystemComponent> ServerAsc;
		FDelegateHandle SpawnHandle;
		/** Shot projectiles spawned on the server since the pawns were resolved. */
		int32 ServerShots = 0;
		int32 SavedShots = 0;

		bool TryResolve()
		{
			ClientWorld = NetPIETest::FindWorld(NM_Client);
			ServerWorld = NetPIETest::FindWorld(NM_ListenServer);
			if (!ClientWorld.IsValid() || !ServerWorld.IsValid())
			{
				return false;
			}
			const APlayerController* ClientController = ClientWorld.IsValid() ? ClientWorld->GetFirstPlayerController() : nullptr;
			const UAbilitySystemComponent* ClientAsc = ClientController
				? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(ClientController->GetPawn()) : nullptr;
			for (ATypicalShooterCharacter* Pawn : TActorRange<ATypicalShooterCharacter>(ServerWorld.Get()))
			{
				ServerAsc = Pawn->GetController() && !Pawn->IsLocallyControlled()
					? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn) : ServerAsc.Get();
			}
			return ClientAsc && ClientAsc->FindAbilitySpecFromInputID(static_cast<int32>(EAttackInputID::PrimaryAttack))
				&& PrimarySpec();
		}

		const FGameplayAbilitySpec* PrimarySpec() const
		{
			return ServerAsc.IsValid() ? ServerAsc->FindAbilitySpecFromInputID(static_cast<int32>(EAttackInputID::PrimaryAttack)) : nullptr;
		}

		void CountServerShots(const TSharedRef<FState>& Self)
		{
			SpawnHandle = ServerWorld->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([Self](AActor* Spawned)
			{
				Self->ServerShots += Spawned && Spawned->IsA<AShotProjectile>() ? 1 : 0;
			}));
		}

		/** Presses / releases the client's fire input the way its bound action does (key events fed to a client PIE
		 * instance don't arrive headless; the key -> action path is covered by Shooting.Flow). */
		void SetClientFireHeld(const bool bHeld) const
		{
			const APlayerController* Controller = ClientWorld.IsValid() ? ClientWorld->GetFirstPlayerController() : nullptr;
			const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
			if (UAttackInputComponent* Input = Pawn ? Pawn->FindComponentByClass<UAttackInputComponent>() : nullptr)
			{
				bHeld ? Input->HandlePressed(EAttackInputID::PrimaryAttack) : Input->HandleReleased(EAttackInputID::PrimaryAttack);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingClientFireTest, "TypicalShooter.Shooting.ClientFire",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingClientFireTest::RunTest(const FString& Parameters)
{
	using namespace ShootingClientFireTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	// Logged by every networked PIE of this branch until main's FShotDamage NetSerialize is merged.
	AddExpectedError(TEXT("Replicated TMaps are not supported"), EAutomationExpectedErrorFlags::Contains, 0);

	EnemyWavesTestGuard::DisableEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->bReady = true;
			State->CountServerShots(State);
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("Listen server PIE did not provide a client pawn with a primary attack within 20 s."));
			return true;
		}
		return false;
	}));

	// Hold fire on the client: the server fires.
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]()
	{
		if (State->bReady)
		{
			State->SetClientFireHeld(true);
		}
	}, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (State->bReady)
		{
			TestTrue(FString::Printf(TEXT("Holding fire on the client fires on the server (%d shots)"), State->ServerShots),
				State->ServerShots > 0);
			State->SetClientFireHeld(false);
		}
	}, 0.6f));

	// After the release (and the burst interval) the server stops firing.
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (State->bReady)
		{
			const FGameplayAbilitySpec* Spec = State->PrimarySpec();
			TestTrue(TEXT("The server sees the fire button released"), Spec && !Spec->InputPressed);
			State->SavedShots = State->ServerShots;
		}
	}, 1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		if (State->bReady)
		{
			TestEqual(TEXT("No shots after the release"), State->ServerShots - State->SavedShots, 0);
			const FGameplayAbilitySpec* Spec = State->PrimarySpec();
			TestFalse(TEXT("The attack has ended on the server"), Spec && Spec->IsActive());
			State->ServerWorld->RemoveOnActorSpawnedHandler(State->SpawnHandle);
		}
	}, 1.f));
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
