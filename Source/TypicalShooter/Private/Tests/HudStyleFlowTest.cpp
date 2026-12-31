// PIE scenario for the HUD style (Docs/Features/HudStyle.md R4-R7): the crosshair is on screen, the interaction list
// shows a container in reach, E opens it and its items carry pixel icons. Saves two screenshots for a visual check
// (rendering editors only): Saved/Screenshots/WindowsEditor/HudStyleFlow_Combat.png and HudStyleFlow_Inventory.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Items/ItemDefinition.h"
#include "ItemsContainer.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Tests/SlateTreeTestUtils.h"
#include "TypicalShooterPlayerController.h"
#include "UI/InventoryUISubsystem.h"
#include "UI/Slate/GridMap.h"
#include "UI/Slate/SlotHeatBars.h"
#include "UI/Widget/GridMapWidget.h"
#include "UI/Widget/SlotHeatWidget.h"
#include "UI/Widget/CrosshairWidget.h"
#include "UI/Widget/InteractionListRowWidget.h"
#include "UI/Widget/InteractionListWidget.h"
#include "UnrealClient.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "UObject/UObjectIterator.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

namespace HudStyleFlowTest
{
	struct FState
	{
		bool bReady = false;
		double WaitStarted = 0.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ATypicalShooterPlayerController> Controller;
		TWeakObjectPtr<ACharacter> Character;
		TWeakObjectPtr<AItemsContainer> Container;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			Controller = World.IsValid() ? Cast<ATypicalShooterPlayerController>(World->GetFirstPlayerController()) : nullptr;
			Character = Controller.IsValid() ? Cast<ACharacter>(Controller->GetPawn()) : nullptr;
			return Character.IsValid() && Character->GetCharacterMovement()->IsMovingOnGround();
		}

		template <typename T>
		T* FindWidget() const
		{
			for (TObjectIterator<T> It; It; ++It)
			{
				if (It->GetWorld() == World.Get() && It->GetCachedWidget().IsValid())
				{
					return *It;
				}
			}
			return nullptr;
		}

		/** Items of the opened container, as the UI sees them. */
		TArray<UInventoryItem*> ContainerItems() const
		{
			TArray<UInventoryItem*> Items;
			for (TObjectIterator<UInventoryItem> It; It; ++It)
			{
				if (It->GetWorld() == World.Get() && It->GetTypedOuter<AItemsContainer>() == Container.Get())
				{
					Items.Add(*It);
				}
			}
			return Items;
		}

		void SendKey(const FKey& Key, const EInputEvent Event) const
		{
			if (UGameViewportClient* ViewportClient = World.IsValid() ? World->GetGameViewport() : nullptr)
			{
				const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
				ViewportClient->InputKey(FInputKeyEventArgs(ViewportClient->Viewport, Device, Key, Event, FPlatformTime::Cycles64()));
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHudStyleFlowTest, "TypicalShooter.HudStyle.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FHudStyleFlowTest::RunTest(const FString& Parameters)
{
	using namespace HudStyleFlowTest;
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

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->bReady = true;
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide a grounded player character within 15 s."));
			return true;
		}
		return false;
	}));

	// 1. Walk up to a container with hand-made test items (the one with a name and icons): it shows up in the interaction list.
	Step([this, State]()
	{
		for (TActorIterator<AItemsContainer> It(State->World.Get()); It; ++It)
		{
			State->Container = *It;
			const bool bHasMedkit = State->ContainerItems().ContainsByPredicate([](const UInventoryItem* Item)
			{
				return Item->GetItemName().ToString().Contains(TEXT("Medkit"));
			});
			if (bHasMedkit)
			{
				break;
			}
		}
		if (TestTrue(TEXT("A level container exists"), State->Container.IsValid()))
		{
			const FVector Target = State->Container->GetActorLocation() + FVector(-60.f, 0.f, 50.f);
			TestTrue(TEXT("Teleported next to the container"), State->Character->TeleportTo(Target, State->Character->GetActorRotation()));
		}
	}, 1.f);
	Step([State]()
	{
		// Look at the container (still in reach), so the screenshot shows it, outlined, with the HUD.
		if (State->Container.IsValid())
		{
			const FVector ToContainer = State->Container->GetActorLocation() - State->Character->GetActorLocation();
			State->Controller->SetControlRotation(ToContainer.Rotation());
		}
		// Every slot has its row; the contract has no soul to absorb.
		UInventoryComponent* Inventory = State->Character->FindComponentByClass<UInventoryComponent>();
		for (int32 Area = 0; Area < Inventory->GetSlotLayout()->Slots.Num(); ++Area)
		{
			Inventory->OpenArea(Area);
		}
		const auto Put = [Inventory](const TCHAR* Name, const FGameplayTag& Role)
		{
			const FString Path = FString::Printf(TEXT("/Game/Items/Definitions/Common/Common/Common/DA_Item_%s.DA_Item_%s"), Name, Name);
			const int32 Slot = Inventory->GetOwner()->FindComponentByClass<UItemBuildComponent>()->FindSlot(Role);
			Inventory->AddItem(LoadObject<UItemDefinition>(nullptr, *Path)->Manifest, Inventory->GetSlotLayout()->Slots[Slot].Location);
		};
		Put(TEXT("Shield"), ItemBuildTags::Item_Role_Shield);
		Put(TEXT("SoulContract"), ItemBuildTags::Item_Role_Rebirth);
		// The screenshot shows a jammed weapon with the mark of the overheat (ItemUpgrades R40).
		const int32 Slot = State->Character->FindComponentByClass<UActiveWeaponComponent>()->GetActiveSlot();
		USlotHeatComponent* Heat = State->Character->FindComponentByClass<USlotHeatComponent>();
		Heat->AddHeat(Slot, Heat->GetRoom(Slot));
	}, 0.5f);

	Step([this, State]()
	{
		const UCrosshairWidget* Crosshair = State->FindWidget<UCrosshairWidget>();
		if (TestNotNull(TEXT("The crosshair is built"), Crosshair))
		{
			TestTrue(TEXT("The crosshair is visible"), Crosshair->GetCachedWidget()->GetVisibility().IsVisible());
		}
		const UGridMapWidget* GridMap = State->FindWidget<UGridMapWidget>();
		TestTrue(TEXT("The map shows the whole grid of the inventory with its slots"), GridMap && GridMap->IsVisible() && GridMap->GetView()
			&& GridMap->GetView()->GetMap().Cells.Num() > GridMap->GetView()->GetMap().Slots.Num() && !GridMap->GetView()->GetMap().Slots.IsEmpty());
		const USlotHeatWidget* Counter = State->FindWidget<USlotHeatWidget>();
		TArray<TSharedRef<SWidget>> HeatBars;
		if (TestNotNull(TEXT("The heat panel is built"), Counter))
		{
			SlateTreeTestUtils::CollectOfType(Counter->GetCachedWidget().ToSharedRef(), TEXT("SSlotHeatBars"), HeatBars);
		}
		TestTrue(TEXT("It shows the heat of the weapon"), !HeatBars.IsEmpty() && StaticCastSharedRef<SSlotHeatBars>(HeatBars[0])->GetRowCount() == 4); // weapon, shield, the built-in dodge, rebirth
		bool bListShowsTarget = false;
		for (TObjectIterator<UInteractionListWidget> It; It; ++It)
		{
			if (It->GetWorld() == State->World.Get())
			{
				for (const UInteractionListRowWidget* Row : It->GetRows())
				{
					bListShowsTarget |= Row && Row->IsKeyHintShown();
				}
			}
		}
		TestTrue(TEXT("The interaction list shows the container with the key hint"), bListShowsTarget);
		FScreenshotRequest::RequestScreenshot(TEXT("HudStyleFlow_Combat"), true, false);
	}, 1.f);
	Step([]() {}, 1.f); // let the screenshot be taken

	// 2. E opens the container and the inventory; its items carry the pixel icons.
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Pressed); }, 0.3f);
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Released); }, 0.1f);
	Step([this, State]()
	{
		TestTrue(TEXT("E opens the container"), State->Controller->GetOpenedItemsContainer() == State->Container.Get());
		UInventoryItem* Medkit = nullptr;
		for (UInventoryItem* Item : State->ContainerItems())
		{
			const UObject* Icon = Item->GetItemIcon().GetResourceObject();
			TestTrue(FString::Printf(TEXT("%s has a pixel icon"), *Item->GetItemName().ToString()),
				Icon && Icon->GetName() != TEXT("T_UE_Logo_M"));
			Medkit = Item->GetItemName().ToString().Contains(TEXT("Medkit")) ? Item : Medkit;
		}
		if (UInventoryUISubsystem* UI = State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>(); UI && Medkit)
		{
			UI->SelectItem(Medkit);
		}
		FScreenshotRequest::RequestScreenshot(TEXT("HudStyleFlow_Inventory"), true, false);
	}, 0.5f);
	Step([]() {}, 1.f); // let the screenshot be taken

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
