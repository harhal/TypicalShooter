// The weapon items of the game fired in Play In Editor: the items are put into the inventory of the player, who stands in front of
// three dummies and pulls the trigger.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Hex/HexFaces.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "Misc/App.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/InputTestKeys.h"
#include "Tests/ItemExampleContent.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"
#include "Tests/TestShooting.h"
#include "UnrealClient.h"
#include "Weapons/ActiveWeaponComponent.h"

namespace WeaponExampleFlow
{
	struct FState
	{
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APlayerController> Controller;
		TWeakObjectPtr<UInventoryComponent> Inventory;
		FHhAxialCoord Slot;
		TWeakObjectPtr<UInventoryItem> Cell;
		TWeakObjectPtr<ATestDummy> Target;
		TWeakObjectPtr<ATestDummy> Beside;
		TWeakObjectPtr<ATestDummy> Behind;
		float SavedBeside = 0.f;
		float SavedBehind = 0.f;

		bool IsReady() const { return Target.IsValid(); }

		bool TryStart()
		{
			World = PIETestWorld::FindAuthority();
			Controller = World.IsValid() ? World->GetFirstPlayerController() : nullptr;
			const APawn* Pawn = Controller.IsValid() ? Controller->GetPawn() : nullptr;
			Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
			const UActiveWeaponComponent* Weapons = Pawn ? Pawn->FindComponentByClass<UActiveWeaponComponent>() : nullptr;
			if (!Inventory.IsValid() || !Weapons || Weapons->GetActiveSlot() == INDEX_NONE)
			{
				return false;
			}
			Slot = Inventory->GetSlotLayout()->Slots[Weapons->GetActiveSlot()].Location;
			SpawnTargets();
			return true;
		}

		void SpawnTargets()
		{
			FVector Eyes;
			FRotator View;
			Controller->GetPlayerViewPoint(Eyes, View);
			View.Pitch = 0.f;
			Controller->SetControlRotation(View);
			const auto Spawn = [&](const float Ahead, const float Right)
			{
				FActorSpawnParameters Params;
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				return World->SpawnActor<ATestDummy>(Eyes + View.RotateVector(FVector(Ahead, Right, 0.f)), View, Params);
			};
			Target = Spawn(500.f, 0.f);
			Beside = Spawn(500.f, 200.f);
			Behind = Spawn(1000.f, 0.f);
		}

		UInventoryItem* Put(const TCHAR* Name, const FHhAxialCoord& Location) const
		{
			const UItemDefinition* Definition = ItemExampleContent::Load(Name);
			if (UInventoryItem* Old = Inventory->GetItemAt(Location))
			{
				Inventory->DestroyItem(Old);
			}
			return Definition ? Inventory->AddItem(Definition->Manifest, Location) : nullptr;
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			if (UGameViewportClient* Viewport = World.IsValid() ? World->GetGameViewport() : nullptr)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				Viewport->InputKey(FInputKeyEventArgs(Viewport->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}
	};

	/** Fn after Delay, if the player was found. */
	inline void Step(const TSharedRef<FState>& State, TFunction<void()> Fn, const float Delay)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Fn = MoveTemp(Fn)]()
		{
			if (State->IsReady())
			{
				Fn();
			}
		}, Delay));
	}

	/** One pull of the trigger. */
	inline void Fire(const TSharedRef<FState>& State)
	{
		const FKey Key = InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack"));
		Step(State, [State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.3f);
		Step(State, [State, Key]() { State->SendKey(Key, IE_Released); }, 0.05f);
	}

	/** Starts the sandbox and waits for a player with a weapon in hand. */
	inline void Start(FAutomationTestBase& Test, const TSharedRef<FState>& State)
	{
		EnemyWavesTestGuard::DisableEnemyWaves();
		TestMaps::StartPIE(TestMaps::Sandbox);
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, State]()
		{
			State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
			if (State->TryStart())
			{
				return true;
			}
			if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
			{
				Test.AddError(TEXT("PIE did not provide a player with a weapon in hand within 15 s."));
				return true;
			}
			return false;
		}));
	}

	inline void Finish()
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		EnemyWavesTestGuard::RestoreEnemyWaves();
	}
}

#endif
