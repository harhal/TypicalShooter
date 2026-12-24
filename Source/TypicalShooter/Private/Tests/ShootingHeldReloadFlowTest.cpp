// Held fire goes on after the reload (Shooting), in Play In Editor with real key events: with a powered magazine, and when
// the reload spends the source's last charge (the attack ability is taken away and granted again meanwhile).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerGridFragment.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/InputTestKeys.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"

namespace ShootingHeldReloadTest
{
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

		UInventoryItem* Weapon() const
		{
			const APawn* Player = Pawn();
			const UPowerGridComponent* Grid = Player ? Player->FindComponentByClass<UPowerGridComponent>() : nullptr;
			return Grid ? Grid->GetActiveReceiver(EReceiverSlot::Weapon) : nullptr;
		}

		/** Leaves one round in the magazine; SourceCharges > 0 also leaves that many charges in every source. */
		void Drain(const int32 SourceCharges) const
		{
			UInventoryItem* Receiver = Weapon();
			if (!Receiver)
			{
				return;
			}
			const UInventoryComponent* Inventory = Pawn()->FindComponentByClass<UInventoryComponent>();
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
			State->Drain(SourceCharges);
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

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
