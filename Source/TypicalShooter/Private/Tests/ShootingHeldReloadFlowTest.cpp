// Held fire goes on after the reload (Shooting), in Play In Editor with real key events: with a powered magazine, and when
// the reload spends the source's last charge (the attack ability is taken away and granted again meanwhile). The same for a
// client in a listen server PIE, where the attack is server-only and key events don't arrive: the input is injected.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Input/GameInputDefinitions.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/InputTestKeys.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"

namespace ShootingHeldReloadTest
{
	UInventoryItem* WeaponOf(const APawn* Pawn)
	{
		const UPowerGridComponent* Grid = Pawn ? Pawn->FindComponentByClass<UPowerGridComponent>() : nullptr;
		return Grid ? Grid->GetActiveReceiver(EReceiverSlot::Weapon) : nullptr;
	}

	/** Leaves one round in the magazine; SourceCharges > 0 also leaves that many charges in every source. */
	void Drain(const APawn* Pawn, const int32 SourceCharges)
	{
		UInventoryItem* Receiver = WeaponOf(Pawn);
		if (!Receiver)
		{
			return;
		}
		const UInventoryComponent* Inventory = Pawn->FindComponentByClass<UInventoryComponent>();
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory->GetPlacedItems())
		{
			const FPowerGrid_ItemFragment* Fragment = Placed.Key->GetItemManifest()->GetFragmentOfType<FPowerGrid_ItemFragment>();
			if (SourceCharges > 0 && Fragment && Fragment->ItemType == EPowerItemType::Source)
			{
				Placed.Key->SetCharge(SourceCharges);
			}
		}
		Receiver->SetCharge(1);
	}

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		int32 Projectiles = 0;
		int32 SavedProjectiles = 0;
		double WaitStarted = 0.0;

		APawn* Pawn() const
		{
			const APlayerController* Controller = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			return Controller ? Controller->GetPawn() : nullptr;
		}

		UInventoryItem* Weapon() const { return WeaponOf(Pawn()); }

		void SendKey(const EInputEvent Event) const
		{
			if (UGameViewportClient* Viewport = World.IsValid() ? World->GetGameViewport() : nullptr)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, Device, InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")),
					Event, FPlatformTime::Cycles64()));
			}
		}
	};

	/** Drains the weapon, holds the attack through the reload and checks that the shooting goes on after it. */
	inline void HoldThroughReload(FAutomationTestBase& Test, const TSharedRef<FState>& State, const int32 SourceCharges,
		const TCHAR* What)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, SourceCharges]()
		{
			Drain(State->Pawn(), SourceCharges);
			State->SavedProjectiles = State->Projectiles;
		}, 2.f));
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]() { State->SendKey(IE_Pressed); }, 0.2f));
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([&Test, State, What]()
		{
			const int32 Fired = State->Projectiles - State->SavedProjectiles;
			Test.TestTrue(FString::Printf(TEXT("%s: the last round and more after the reload, %d fired"), What, Fired), Fired > 1);
			State->SendKey(IE_Released);
		}, 3.f));
	}
}

namespace ShootingHeldReloadTest
{
	struct FNetState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<UWorld> ClientWorld;
		TWeakObjectPtr<APawn> ServerPawn;
		int32 Projectiles = 0;
		int32 SavedProjectiles = 0;
		double WaitStarted = 0.0;
		double HoldStarted = 0.0;

		bool TryResolve()
		{
			ClientWorld = NetPIETest::FindWorld(NM_Client);
			UWorld* ServerWorld = NetPIETest::FindWorld(NM_ListenServer);
			if (!ClientWorld.IsValid() || !ServerWorld)
			{
				return false;
			}
			for (ATypicalShooterCharacter* Character : TActorRange<ATypicalShooterCharacter>(ServerWorld))
			{
				ServerPawn = Character->GetController() && !Character->IsLocallyControlled() ? Character : ServerPawn.Get();
			}
			const APlayerController* Controller = ClientWorld->GetFirstPlayerController();
			return Controller && WeaponOf(Controller->GetPawn()) && WeaponOf(ServerPawn.Get());
		}

		/** Holds the client's attack input for this frame, the way a held button reaches the bound actions. */
		void HoldFire() const
		{
			const APlayerController* Controller = ClientWorld.IsValid() ? ClientWorld->GetFirstPlayerController() : nullptr;
			const ULocalPlayer* Player = Controller ? Controller->GetLocalPlayer() : nullptr;
			if (UEnhancedInputLocalPlayerSubsystem* Input =
				Player ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player) : nullptr)
			{
				Input->InjectInputForAction(GameInput::LoadAction(EGameInputAction::PrimaryAttack), FInputActionValue(true), {}, {});
			}
		}
	};

	/** The client's counterpart of HoldThroughReload. */
	void ClientHoldThroughReload(FAutomationTestBase& Test, const TSharedRef<FNetState>& State, const int32 SourceCharges,
		const TCHAR* What)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, SourceCharges]()
		{
			Drain(State->ServerPawn.Get(), SourceCharges);
			State->SavedProjectiles = State->Projectiles;
			State->HoldStarted = 0.0;
		}, 3.f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, State, What]()
		{
			State->HoldStarted = State->HoldStarted == 0.0 ? FPlatformTime::Seconds() : State->HoldStarted;
			const double Elapsed = FPlatformTime::Seconds() - State->HoldStarted;
			// The drained magazine reaches the client first.
			if (Elapsed < 0.5)
			{
				return false;
			}
			if (Elapsed < 4.0)
			{
				State->HoldFire();
				return false;
			}
			const int32 Fired = State->Projectiles - State->SavedProjectiles;
			Test.TestTrue(FString::Printf(TEXT("%s: the last round and more after the reload, %d fired"), What, Fired), Fired > 1);
			return true;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingHeldReloadFlowTest, "TypicalShooter.Shooting.HeldReloadFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingHeldReloadFlowTest::RunTest(const FString& Parameters)
{
	using namespace ShootingHeldReloadTest;
	const TSharedRef<FState> State = MakeShared<FState>();

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		State->World = PIETestWorld::FindAuthority();
		if (State->Weapon())
		{
			State->World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([State](AActor* Spawned)
			{
				State->Projectiles += Spawned && Spawned->IsA<AShotProjectile>() ? 1 : 0;
			}));
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a player with a weapon receiver within 15 s."));
			return true;
		}
		return false;
	}));

	HoldThroughReload(*this, State, 0, TEXT("Powered weapon"));
	HoldThroughReload(*this, State, 1, TEXT("Reload spending the source's last charge"));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingClientHeldReloadTest, "TypicalShooter.Shooting.ClientHeldReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingClientHeldReloadTest::RunTest(const FString& Parameters)
{
	using namespace ShootingHeldReloadTest;
	const TSharedRef<FNetState> State = MakeShared<FNetState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->ServerPawn->GetWorld()->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([State](AActor* Spawned)
			{
				State->Projectiles += Spawned && Spawned->IsA<AShotProjectile>() ? 1 : 0;
			}));
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 20.0)
		{
			AddError(TEXT("Listen server PIE did not provide a client with a weapon receiver within 20 s."));
			return true;
		}
		return false;
	}));

	ClientHoldThroughReload(*this, State, 0, TEXT("Client, powered weapon"));
	ClientHoldThroughReload(*this, State, 1, TEXT("Client, reload spending the source's last charge"));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
