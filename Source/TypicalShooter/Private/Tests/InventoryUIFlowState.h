// What the PIE test of the inventory screen works on: the player, the HUD's widgets and a container of the running map.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/Widget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "ItemsContainer.h"
#include "Tests/PIETestWorld.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "UObject/UObjectIterator.h"

namespace InventoryUIFlowTest
{
	inline UWorld* FindPIEWorld()
	{
		return PIETestWorld::FindAuthority();
	}

	/** Reads a UObject property by name (used for Blueprint-defined widget variables). */
	inline UObject* GetObjectProperty(const UObject* Object, const FName Name)
	{
		if (!Object)
		{
			return nullptr;
		}
		const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Object->GetClass(), Name);
		return Property ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
	}

	inline bool IsWidgetShown(const UObject* Owner, const FName WidgetName)
	{
		const UWidget* Widget = Cast<UWidget>(GetObjectProperty(Owner, WidgetName));
		return Widget && Widget->IsVisible();
	}

	inline const UInventoryScreenWidget* GetScreen(const UObject* Hud)
	{
		return Cast<UInventoryScreenWidget>(GetObjectProperty(Hud, TEXT("InventoryScreen")));
	}

	/** The screen's grid bound to the pawn's own inventory. */
	inline const UInventoryGridWidget* FindPawnInventoryGrid(const UWorld* World)
	{
		for (TObjectIterator<UInventoryGridWidget> It; It; ++It)
		{
			if (It->bShowOwningPawnInventory && It->GetWorld() == World && It->GetSlateGrid().IsValid())
			{
				return *It;
			}
		}
		return nullptr;
	}

	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<AItemsContainer> Container;
		FVector SavedLocation = FVector::ZeroVector;
		int32 NumContainerItems = 0;
		/** Items of the character's starting loadout (power grid), already in the player inventory. */
		int32 NumStartingItems = 0;

		int32 NumItemsBeforeDestroy = 0;
		UObject* GetHUD() const { return GetObjectProperty(Controller.Get(), TEXT("HUD")); }

		/** Tries to resolve PIE objects; true once everything (incl. the BP-created HUD) exists. */
		bool TryResolve()
		{
			World = FindPIEWorld();
			if (!World.IsValid())
			{
				return false;
			}
			Controller = Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController());
			if (!Controller.IsValid() || !Controller->GetPawn() || !GetHUD())
			{
				return false;
			}
			for (TActorIterator<AItemsContainer> It(World.Get()); It; ++It)
			{
				Container = *It;
				break;
			}
			return Container.IsValid();
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr;
			if (!ViewportClient)
			{
				return;
			}
			const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
			ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
		}
	};
}

#endif
