// End-to-end shooting check in Play In Editor: the player fires the weapon at a target dummy, throws a grenade, raises
// the shield, with real key events (UGameViewportClient::InputKey), and can't fire with the inventory open.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "Grenade/GrenadeProjectile.h"
#include "InventoryComponent.h"
#include "PowerGrid/PowerSourceStatus.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "PowerGrid/ReceiverStatusDisplay.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/TargetDummy.h"
#include "Tests/PIETestWorld.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "TypicalShooterPlayerController.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"
#include "Tests/TestShooting.h"

namespace ShootingFlowTest
{
	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<UAbilitySystemComponent> Asc;
		TWeakObjectPtr<ATargetDummy> Dummy;
		float SavedDamage = 0.f;
		/** Projectiles spawned in the PIE world since the pawn was resolved. */
		int32 Projectiles = 0;
		int32 SavedProjectiles = 0;
		/** Grenades thrown in the PIE world since the pawn was resolved. */
		int32 Grenades = 0;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			Controller = World.IsValid() ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			APawn* Pawn = Controller.IsValid() ? Controller->GetPawn() : nullptr;
			Asc = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Pawn);
			return Asc.IsValid() && Asc->GetSet<UAttackAttributeSet>() && Asc->GetActivatableAbilities().Num() > 0;
		}

		/** Target dummy 400 cm straight ahead of the player's view. */
		void SpawnDummyInFront()
		{
			FVector ViewLocation;
			FRotator ViewRotation;
			Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
			ViewRotation.Pitch = 0.f;
			Controller->SetControlRotation(ViewRotation);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Dummy = World->SpawnActor<ATestDummy>(ViewLocation + ViewRotation.Vector() * 400.f, ViewRotation, Params);
		}

		float Attribute(const EAttackSlot Slot, const EAttackAttribute Attribute) const
		{
			return Asc->GetNumericAttribute(UAttackAttributeSet::GetAttribute(Slot, Attribute));
		}

		static void CountProjectiles(const TSharedRef<FState>& State)
		{
			State->World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateLambda([State](AActor* Spawned)
			{
				State->Projectiles += Spawned && Spawned->IsA<AShotProjectile>() ? 1 : 0;
				State->Grenades += Spawned && Spawned->IsA<AGrenadeProjectile>() ? 1 : 0;
			}));
		}

		float Damage() const { return Dummy.IsValid() ? Dummy->GetTotalDamageTaken() : 0.f; }

		APawn* PlayerPawn() const { return Controller->GetPawn(); }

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShootingFlowTest, "TypicalShooter.Shooting.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShootingFlowTest::RunTest(const FString& Parameters)
{
	using namespace ShootingFlowTest;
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
	auto Tap = [&Step, State](const FKey Key)
	{
		Step([State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.0f);
		Step([State, Key]() { State->SendKey(Key, IE_Released); }, 0.05f);
	};
	auto Save = [&Step, State]()
	{
		Step([State]() { State->SavedDamage = State->Damage(); State->SavedProjectiles = State->Projectiles; }, 0.0f);
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->bReady = true;
			FState::CountProjectiles(State);
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a player pawn with attack attributes and abilities within 15 s."));
			return true;
		}
		return false;
	}));

	// 1. Default attack stats are applied, a dummy stands in front of the player.
	Step([this, State]()
	{
		TestEqual(TEXT("Primary damage from the starting rifle receiver"), State->Attribute(EAttackSlot::Primary, EAttackAttribute::DamagePhysical), 10.f);
		// The starting loadout comes paid for: loaded receivers and a full pain converter (power sources R16).
		const TArray<FPowerSourceStatus> Sources = PowerSourceStatus::Build(
			*State->PlayerPawn()->FindComponentByClass<UInventoryComponent>(), nullptr);
		TestTrue(FString::Printf(TEXT("The starting pain converter is full (%d/%d)"), Sources.Num() ? Sources[0].Charge : -1,
			Sources.Num() ? Sources[0].Capacity : -1), Sources.Num() == 1 && Sources[0].Charge == Sources[0].Capacity);
		State->SpawnDummyInFront();
	}, 0.5f);

	// 2. LMB fires the primary attack at the dummy.
	Save();
	Tap(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")));
	Step([this, State]()
	{
		TestEqual(TEXT("LMB fires one primary projectile"), State->Projectiles - State->SavedProjectiles, 1);
		TestTrue(FString::Printf(TEXT("Primary projectile hits the dummy (damage %.1f)"), State->Damage()), State->Damage() > 0.f);
	}, 0.4f);

	// 3. RMB throws the starting grenade (receiver abilities R5, R13) at the floor before the dummy; it explodes there
	//    after its fuse. The view is lowered for the throw and levelled again afterwards.
	Save();
	Step([State]() { State->Controller->SetControlRotation(State->Controller->GetControlRotation() + FRotator(-50.f, 0.f, 0.f)); }, 0.0f);
	Tap(InputTestKeys::Keyboard(TEXT("IA_Grenade")));
	Step([State]() { State->Controller->SetControlRotation(State->Controller->GetControlRotation() + FRotator(50.f, 0.f, 0.f)); }, 0.0f);
	Step([this, State]()
	{
		TestEqual(TEXT("RMB throws one grenade"), State->Grenades, 1);
		TestEqual(TEXT("... and fires no bullet"), State->Projectiles, State->SavedProjectiles);
		const UReceiverCooldownsComponent* Cooldowns = State->PlayerPawn()->FindComponentByClass<UReceiverCooldownsComponent>();
		TestTrue(TEXT("The grenade slot cools down (R16)"), Cooldowns && !Cooldowns->IsReady(EReceiverSlot::Grenade));
	}, 0.2f);
	Step([this, State]()
	{
		TestTrue(FString::Printf(TEXT("The grenade explosion hurts the dummy (%.1f -> %.1f)"), State->SavedDamage, State->Damage()),
			State->Damage() > State->SavedDamage);
	}, 1.8f);

	// 3a. Q raises the shield (R5, R17); the HUD counter shows it (R19).
	Tap(InputTestKeys::Keyboard(TEXT("IA_Shield")));
	Step([this, State]()
	{
		const UShieldComponent* Shield = State->PlayerPawn()->FindComponentByClass<UShieldComponent>();
		TestTrue(TEXT("Q raises the starting shield"), Shield && Shield->IsUp());
		const FReceiverSlotStatus Hud = ReceiverStatusDisplay::GetStatus(*State->PlayerPawn(), EReceiverSlot::Shield);
		TestTrue(TEXT("The HUD shows the shield, full"), Hud.State == EReceiverSlotState::Active && Hud.Fraction == 1.f);
	}, 0.2f);

	// 4. R reloads the partly spent magazine (power sources R10): the rounds left are dropped, it loads after the reload time.
	Save();
	Tap(InputTestKeys::Keyboard(TEXT("IA_Reload")));
	Step([this, State]()
	{
		const UReceiverChargeComponent* Charge = State->PlayerPawn()->FindComponentByClass<UReceiverChargeComponent>();
		TestEqual(TEXT("R fires nothing"), State->Projectiles, State->SavedProjectiles);
		TestTrue(TEXT("R reloads the weapon"), Charge && Charge->IsReloading(EReceiverSlot::Weapon));
	}, 0.2f);
	Step([this, State]()
	{
		const UReceiverChargeComponent* Charge = State->PlayerPawn()->FindComponentByClass<UReceiverChargeComponent>();
		TestFalse(TEXT("... and is loaded after the reload time"), Charge && Charge->IsReloading(EReceiverSlot::Weapon));
	}, 2.f);

	// 5. No firing with the inventory open.
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Save();
	Tap(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")));
	Step([this, State]()
	{
		TestTrue(TEXT("Inventory is open"), State->Controller->IsInventoryOpened());
		TestEqual(TEXT("LMB does not fire with the inventory open"), State->Projectiles, State->SavedProjectiles);
	}, 0.4f);
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));

	// 6. Gamepad right trigger fires the primary attack.
	Save();
	Tap(InputTestKeys::Gamepad(TEXT("IA_PrimaryAttack")));
	Step([this, State]()
	{
		TestEqual(TEXT("RT fires one primary projectile"), State->Projectiles - State->SavedProjectiles, 1);
	}, 0.4f);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
