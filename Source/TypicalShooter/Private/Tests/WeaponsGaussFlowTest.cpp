// The design's example in Play In Editor (ItemUpgrades, "Пример"): the gauss with a power cell, a radiator and rockets around
// it explodes; without the power cell it pierces again.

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

namespace WeaponsGaussFlowTest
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsGaussFlowTest, "TypicalShooter.Weapons.GaussFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeaponsGaussFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponsGaussFlowTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto Step = [State](TFunction<void()> Fn, const float Delay)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Fn = MoveTemp(Fn)]()
		{
			if (State->IsReady())
			{
				Fn();
			}
		}, Delay));
	};
	const auto Fire = [&Step, State]
	{
		const FKey Key = InputTestKeys::Keyboard(TEXT("IA_PrimaryAttack"));
		Step([State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.3f);
		Step([State, Key]() { State->SendKey(Key, IE_Released); }, 0.05f);
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryStart())
		{
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a player with a weapon in hand within 15 s."));
			return true;
		}
		return false;
	}));

	// 1. The whole example: the explosion reaches the neighbour, nothing flies on.
	Step([this, State]()
	{
		TestNotNull(TEXT("The gauss lies in the slot"), State->Put(TEXT("Gauss"), State->Slot));
		State->Cell = State->Put(TEXT("PowerCell"), HexFaces::GetNeighbor(State->Slot, EHexFace::TopLeft));
		State->Put(TEXT("Radiator"), HexFaces::GetNeighbor(State->Slot, EHexFace::BottomLeft));
		State->Put(TEXT("Rockets"), HexFaces::GetNeighbor(State->Slot, EHexFace::Right));
	}, 0.3f);
	Fire();
	Step([this, State]()
	{
		if (FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("WeaponsGaussFlow_Hit"), true, false);
		}
		TestTrue(TEXT("The shot hits"), State->Target->GetTotalDamageTaken() > 0.f);
		State->SavedBeside = State->Beside->GetTotalDamageTaken();
		State->SavedBehind = State->Behind->GetTotalDamageTaken();
		TestTrue(TEXT("The rockets explode"), State->SavedBeside > 0.f);
		TestEqual(TEXT("... and the shot does not pierce"), State->SavedBehind, 0.f);
		if (State->Cell.IsValid())
		{
			State->Inventory->DestroyItem(State->Cell.Get());
		}
	}, 0.6f);

	// 2. Without the power cell the rockets do nothing: the gauss pierces.
	Fire();
	Step([this, State]()
	{
		TestEqual(TEXT("No explosion without the power cell"), State->Beside->GetTotalDamageTaken(), State->SavedBeside);
		TestTrue(TEXT("... the shot goes through the target"), State->Behind->GetTotalDamageTaken() > State->SavedBehind);
	}, 0.6f);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
