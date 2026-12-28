// Held fire goes on once the jammed weapon has cooled (ItemUpgrades R18, R19), in Play In Editor with real key events. The same
// for a client in a listen server PIE, where the attack is server-only and key events don't arrive: the input is injected.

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
#include "ItemBuild/ItemBuildComponent.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/InputTestKeys.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"
#include "TypicalShooterCharacter.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponHeatComponent.h"

namespace ShootingHeldFireTest
{
	/** Slot of the weapon in hand; INDEX_NONE if nothing works there. */
	int32 WeaponSlotOf(const APawn* Pawn)
	{
		const UActiveWeaponComponent* Weapons = Pawn ? Pawn->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
		const UItemBuildComponent* Builds = Pawn ? Pawn->FindComponentByClass<UItemBuildComponent>() : nullptr;
		const FItemSlotBuild* Build = Weapons && Builds ? Builds->GetSlotBuild(Weapons->GetActiveSlot()) : nullptr;
		return Build && Build->GetBase() ? Weapons->GetActiveSlot() : INDEX_NONE;
	}

	/** Heats the weapon in hand to its limit; false if it did not jam. */
	bool Jam(const APawn* Pawn)
	{
		constexpr float MoreThanAnyLimit = 100000.f;
		UWeaponHeatComponent* Heat = Pawn ? Pawn->FindComponentByClass<UWeaponHeatComponent>() : nullptr;
		return Heat && Heat->AddHeat(WeaponSlotOf(Pawn), MoreThanAnyLimit) && Heat->IsJammed(WeaponSlotOf(Pawn));
	}

	bool IsJammed(const APawn* Pawn)
	{
		const UWeaponHeatComponent* Heat = Pawn ? Pawn->FindComponentByClass<UWeaponHeatComponent>() : nullptr;
		return Heat && Heat->IsJammed(WeaponSlotOf(Pawn));
	}

	struct FState
	{
		TWeakObjectPtr<UWorld> World;
		int32 Projectiles = 0;
		double WaitStarted = 0.0;

		APawn* Pawn() const
		{
			const APlayerController* Controller = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			return Controller ? Controller->GetPawn() : nullptr;
		}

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

	/** Watches a weapon that was jammed with the button held; Tick is called every frame. */
	struct FHeldFire
	{
		int32 FiredWhileJammed = 0;
		double Started = 0.0;
		double Cooled = 0.0;

		/** True once the weapon had a second to fire after cooling, or never cooled. */
		bool Tick(FAutomationTestBase& Test, const APawn* ServerPawn, const int32 Fired)
		{
			const double Now = FPlatformTime::Seconds();
			Started = Started == 0.0 ? Now : Started;
			if (Cooled == 0.0 && IsJammed(ServerPawn))
			{
				FiredWhileJammed = Fired;
				return !Test.TestTrue(TEXT("The jammed weapon cools down"), Now - Started < 20.0);
			}
			Cooled = Cooled == 0.0 ? Now : Cooled;
			if (Now - Cooled < 1.5)
			{
				return false;
			}
			Test.TestEqual(TEXT("A jammed weapon does not fire"), FiredWhileJammed, 0);
			Test.TestTrue(FString::Printf(TEXT("The held button fires again after the jam, %d fired"), Fired), Fired > 1);
			return true;
		}
	};

	struct FNetState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<UWorld> ClientWorld;
		TWeakObjectPtr<APawn> ServerPawn;
		int32 Projectiles = 0;
		double WaitStarted = 0.0;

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
			return Controller && WeaponSlotOf(Controller->GetPawn()) != INDEX_NONE && WeaponSlotOf(ServerPawn.Get()) != INDEX_NONE;
		}

		/** Holds the client's input of Action for this frame, the way a held button reaches the bound actions. */
		void Hold(const EGameInputAction Action) const
		{
			const APlayerController* Controller = ClientWorld.IsValid() ? ClientWorld->GetFirstPlayerController() : nullptr;
			const ULocalPlayer* Player = Controller ? Controller->GetLocalPlayer() : nullptr;
			if (UEnhancedInputLocalPlayerSubsystem* Input =
				Player ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player) : nullptr)
			{
				Input->InjectInputForAction(GameInput::LoadAction(Action), FInputActionValue(true), {}, {});
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingHeldFireFlowTest, "TypicalShooter.Shooting.HeldFireFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingHeldFireFlowTest::RunTest(const FString& Parameters)
{
	using namespace ShootingHeldFireTest;
	const TSharedRef<FState> State = MakeShared<FState>();

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		State->World = PIETestWorld::FindAuthority();
		if (WeaponSlotOf(State->Pawn()) != INDEX_NONE)
		{
			State->World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([State](AActor* Spawned)
			{
				State->Projectiles += Spawned && Spawned->IsA<AShotProjectile>() ? 1 : 0;
			}));
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a player with a weapon within 15 s."));
			return true;
		}
		return false;
	}));

	const TSharedRef<FHeldFire> Held = MakeShared<FHeldFire>();
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		TestTrue(TEXT("The heated weapon jams"), Jam(State->Pawn()));
		State->SendKey(IE_Pressed);
	}, 1.f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Held]()
	{
		return Held->Tick(*this, State->Pawn(), State->Projectiles);
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->SendKey(IE_Released);
		return true;
	}));

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingClientHeldFireTest, "TypicalShooter.Shooting.ClientHeldFire",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingClientHeldFireTest::RunTest(const FString& Parameters)
{
	using namespace ShootingHeldFireTest;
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
			AddError(TEXT("Listen server PIE did not provide a client with a weapon within 20 s."));
			return true;
		}
		return false;
	}));

	const TSharedRef<FHeldFire> Held = MakeShared<FHeldFire>();
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, State]()
	{
		TestTrue(TEXT("The heated weapon jams"), Jam(State->ServerPawn.Get()));
	}, 2.f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.5f)); // the jam reaches the client first
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, Held]()
	{
		State->Hold(EGameInputAction::PrimaryAttack);
		return Held->Tick(*this, State->ServerPawn.Get(), State->Projectiles);
	}));

	// The client's cooling key cools on the server while it is held (R20).
	const TSharedRef<double> CoolingStarted = MakeShared<double>(0.0);
	const auto CooledSlot = [State] { return State->ServerPawn->FindComponentByClass<UWeaponHeatComponent>()->GetActivelyCooledSlot(); };
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State]() { Jam(State->ServerPawn.Get()); }, 0.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.3f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, CoolingStarted, CooledSlot]()
	{
		State->Hold(EGameInputAction::Reload);
		*CoolingStarted = *CoolingStarted == 0.0 ? FPlatformTime::Seconds() : *CoolingStarted;
		if (FPlatformTime::Seconds() - *CoolingStarted < 0.5)
		{
			return false;
		}
		TestEqual(TEXT("The client's held key cools its weapon on the server"), CooledSlot(), WeaponSlotOf(State->ServerPawn.Get()));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, CooledSlot]()
	{
		TestEqual(TEXT("... and let go, no more"), CooledSlot(), static_cast<int32>(INDEX_NONE));
	}, 0.5f));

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
