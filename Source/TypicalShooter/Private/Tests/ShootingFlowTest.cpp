// End-to-end shooting check in Play In Editor: the player fires the starting pistol (ItemUpgrades R2a) at a target dummy, takes the grenade launcher,
// raises the shield, with real key events (UGameViewportClient::InputKey), and can't fire with the inventory open.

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
#include "InventoryItem.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildTags.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/TargetDummy.h"
#include "Tests/PIETestWorld.h"
#include "Tests/StartingItemsTestContent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "TypicalShooterPlayerController.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"
#include "Tests/TestShooting.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "ItemBuild/SlotHeatComponent.h"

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

		int32 WeaponSlot() const
		{
			const UActiveWeaponComponent* Weapons = PlayerPawn()->FindComponentByClass<UActiveWeaponComponent>();
			return Weapons ? Weapons->GetActiveSlot() : INDEX_NONE;
		}

		/** The weapon of the starting set and what lies in the slot in hand change places; again, and all is as before. */
		bool SwapStartingWeapon() const { return MoveStartingItem(ItemBuildTags::Item_Role_Weapon, WeaponSlot()); }

		int32 ShieldSlot() const
		{
			return PlayerPawn()->FindComponentByClass<UInventoryComponent>()->GetSlotLayout()->Slots.IndexOfByPredicate(
				[](const FInventorySlot& Slot) { return Slot.Role == ItemBuildTags::Item_Role_Shield; });
		}

		/** Health the player loses to a hit of Amount. */
		float HitPlayer(const float Amount) const
		{
			const float Before = Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute());
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			PlayerPawn()->FindComponentByClass<UGasDamageReceiverComponent>()->ReceiveShotDamage(Damage, FHitResult());
			return Before - Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute());
		}

		/** The starting item with Role and what lies in Slot change places. */
		bool MoveStartingItem(const FGameplayTag& Role, const int32 Slot) const
		{
			UInventoryComponent& Inventory = *PlayerPawn()->FindComponentByClass<UInventoryComponent>();
			for (const FStartingInventoryItem& Starting : StartingItemsTest::Get())
			{
				const FItemBuild_ItemFragment* Build = Starting.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>();
				UInventoryItem* Item = Inventory.GetItemAt(Starting.Location);
				if (Item && Build && Build->HasRole(Role))
				{
					return Inventory.TransferItem(Item, &Inventory, Inventory.GetSlotLayout()->Slots[Slot].Location);
				}
			}
			return false;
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
		const UItemBuildComponent* Builds = State->PlayerPawn()->FindComponentByClass<UItemBuildComponent>();
		const FItemSlotBuild* Build = Builds ? Builds->GetSlotBuild(State->WeaponSlot()) : nullptr;
		TestTrue(TEXT("The built-in weapon is in hand"), Build && Build->bBuiltIn);
		// The starting loadout comes paid for: a full pain converter (power sources R16).
		int32 Sources = 0;
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : State->PlayerPawn()->FindComponentByClass<UInventoryComponent>()->GetPlacedItems())
		{
			if (const FPowerSourceParams* Source = PowerSourceCharge::FindChargedSource(Placed.Key))
			{
				++Sources;
				TestEqual(TEXT("The starting pain converter is full"), static_cast<int32>(Placed.Key->GetCharge()), static_cast<int32>(Source->Capacity));
			}
		}
		TestEqual(TEXT("... it is the only source"), Sources, 1);
		State->SpawnDummyInFront();
	}, 0.5f);

	// 2. LMB fires the primary attack at the dummy.
	Save();
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")), IE_Pressed); }, 0.0f);
	Step([this, State]()
	{
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")), IE_Released);
		// At once: the heat of one shot is soon gone.
		const USlotHeatComponent* Heat = State->PlayerPawn()->FindComponentByClass<USlotHeatComponent>();
		TestTrue(TEXT("The shot heats the weapon's slot"), Heat && Heat->GetHeat(State->WeaponSlot()) > 0.f);
	}, 0.05f);
	Step([this, State]()
	{
		TestEqual(TEXT("LMB fires one primary projectile"), State->Projectiles - State->SavedProjectiles, 1);
		TestTrue(FString::Printf(TEXT("Primary projectile hits the dummy (damage %.1f)"), State->Damage()), State->Damage() > 0.f);
	}, 0.4f);

	// 3. The grenade launcher of the starting set (ItemUpgrades R4) put into the slot: its grenade falls on the floor before the
	//    dummy and explodes there after its fuse. The view is lowered for the shot and levelled again afterwards.
	Step([this, State]() { TestTrue(TEXT("The starting set has a grenade launcher"), State->SwapStartingWeapon()); }, 0.0f);
	Save();
	Step([State]() { State->Controller->SetControlRotation(State->Controller->GetControlRotation() + FRotator(-50.f, 0.f, 0.f)); }, 0.0f);
	Tap(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")));
	Step([State]() { State->Controller->SetControlRotation(State->Controller->GetControlRotation() + FRotator(50.f, 0.f, 0.f)); }, 0.0f);
	Step([this, State]()
	{
		TestEqual(TEXT("LMB fires one grenade"), State->Grenades, 1);
		TestEqual(TEXT("... and no bullet"), State->Projectiles - State->SavedProjectiles, 1);
	}, 0.2f);
	Step([this, State]()
	{
		TestTrue(FString::Printf(TEXT("The grenade explosion hurts the dummy (%.1f -> %.1f)"), State->SavedDamage, State->Damage()),
			State->Damage() > State->SavedDamage);
		State->SwapStartingWeapon(); // the pistol is in hand again
	}, 1.8f);

	// 3a. The shield of the starting set stops hits by itself, once its slot is open (ItemUpgrades R23).
	Step([this, State]()
	{
		const int32 Slot = State->ShieldSlot();
		TestTrue(TEXT("Without a shield in the slot a hit hurts"), State->HitPlayer(1.f) > 0.f);
		State->PlayerPawn()->FindComponentByClass<UInventoryComponent>()->OpenArea(Slot);
		TestTrue(TEXT("The starting set has a shield"), State->MoveStartingItem(ItemBuildTags::Item_Role_Shield, Slot));
		TestEqual(TEXT("The shield stops the hit"), State->HitPlayer(10.f), 0.f);
		const USlotHeatComponent* Heat = State->PlayerPawn()->FindComponentByClass<USlotHeatComponent>();
		TestTrue(TEXT("... which heats its slot"), Heat->GetHeat(Slot) > 0.f);
	}, 0.2f);

	// 4. No firing with the inventory open.
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Save();
	Tap(InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack")));
	Step([this, State]()
	{
		TestTrue(TEXT("Inventory is open"), State->Controller->IsInventoryOpened());
		TestEqual(TEXT("LMB does not fire with the inventory open"), State->Projectiles, State->SavedProjectiles);
	}, 0.4f);
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));

	// 5. Gamepad right trigger fires the primary attack.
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
