// End-to-end check of the inventory screen / container flow in Play In Editor.
//
// Starts PIE on the test map Lvl_TestSandbox (TestMaps::Sandbox: at least one AItemsContainer).
// Keys are fed through UGameViewportClient::InputKey, i.e. the entry point real keyboard input uses
// after Slate, so the Enhanced Input mappings (IMC_Default: Tab, E, W, SpaceBar) and the
// controller / BP wiring are exercised for real.
// Not covered: OS -> Slate focus routing (whether the game viewport actually has keyboard focus).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/Widget.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "Tests/PIETestWorld.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Engine/LocalPlayer.h"
#include "InventoryItem.h"
#include "TypicalShooterPlayerController.h"
#include "Tests/StartingItemsTestContent.h"
#include "UI/InventoryUISubsystem.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/CharacterSheet/CharacterPreviewComponent.h"
#include "UI/Slate/InventoryKeyHintsLine.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "GameFramework/PawnMovementComponent.h"
#include "UObject/UObjectIterator.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

namespace InventoryUIFlowTest
{
	UWorld* FindPIEWorld()
	{
		return PIETestWorld::FindAuthority();
	}

	/** Reads a UObject property by name (used for Blueprint-defined widget variables). */
	UObject* GetObjectProperty(const UObject* Object, const FName Name)
	{
		if (!Object)
		{
			return nullptr;
		}
		const FObjectPropertyBase* Property = FindFProperty<FObjectPropertyBase>(Object->GetClass(), Name);
		return Property ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
	}

	bool IsWidgetShown(const UObject* Owner, const FName WidgetName)
	{
		const UWidget* Widget = Cast<UWidget>(GetObjectProperty(Owner, WidgetName));
		return Widget && Widget->IsVisible();
	}

	const UInventoryScreenWidget* GetScreen(const UObject* Hud)
	{
		return Cast<UInventoryScreenWidget>(GetObjectProperty(Hud, TEXT("InventoryScreen")));
	}

	/** The screen's grid bound to the pawn's own inventory. */
	const UInventoryGridWidget* FindPawnInventoryGrid(const UWorld* World)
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryUIFlowTest, "TypicalShooter.Inventory.UIFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInventoryUIFlowTest::RunTest(const FString& Parameters)
{
	using namespace InventoryUIFlowTest;

	const TSharedRef<FState> State = MakeShared<FState>();

	// Runs Fn after Delay seconds, only if the PIE setup succeeded.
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
	// Taps a key: press now, release shortly after.
	auto Tap = [&Step, State](const FKey Key)
	{
		Step([State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.0f);
		Step([State, Key]() { State->SendKey(Key, IE_Released); }, 0.1f);
	};

	// 0. Start PIE and wait (up to 15 s) for the controller, pawn, HUD and a container.
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		if (State->WaitStarted == 0.0)
		{
			State->WaitStarted = FPlatformTime::Seconds();
		}
		if (State->TryResolve())
		{
			State->bReady = true;
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide ATypicalShooterPlayerController + pawn + HUD + AItemsContainer within 15 s."));
			return true;
		}
		return false;
	}));

	// 1. Initial state.
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		TestFalse(TEXT("Inventory is closed at start"), PC->IsInventoryOpened());
		TestFalse(TEXT("No mouse cursor at start"), PC->bShowMouseCursor);
		TestFalse(TEXT("InventoryScreen hidden at start"), IsWidgetShown(State->GetHUD(), TEXT("InventoryScreen")));
	}, 0.5f);

	// 2. Tab opens and closes the inventory.
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		TestTrue(TEXT("Tab opens the inventory"), PC->IsInventoryOpened());
		TestTrue(TEXT("Mouse cursor shown with inventory"), PC->bShowMouseCursor);
		TestTrue(TEXT("InventoryScreen shown"), IsWidgetShown(State->GetHUD(), TEXT("InventoryScreen")));
		const UInventoryScreenWidget* Screen = GetScreen(State->GetHUD());
		if (TestNotNull(TEXT("BP_HUD holds the C++ screen"), Screen))
		{
			TestFalse(TEXT("Container panel hidden without a container"), Screen->IsContainerShown());
			TestNotNull(TEXT("The character is pictured"), Screen->GetPreview());
		}
		TestFalse(TEXT("The combat HUD is hidden"), IsWidgetShown(State->GetHUD(), TEXT("HealthCounter")));
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		TestFalse(TEXT("Second Tab closes the inventory"), PC->IsInventoryOpened());
		TestFalse(TEXT("Mouse cursor hidden again"), PC->bShowMouseCursor);
		TestFalse(TEXT("InventoryScreen hidden again"), IsWidgetShown(State->GetHUD(), TEXT("InventoryScreen")));
		TestTrue(TEXT("The combat HUD is back"), IsWidgetShown(State->GetHUD(), TEXT("HealthCounter")));
		const UInventoryScreenWidget* Screen = GetScreen(State->GetHUD());
		TestTrue(TEXT("The preview is gone"), Screen && !Screen->GetPreview());
	});

	// 3. Walk up to a container (teleport), let the async interaction overlap update, press E.
	Step([State]()
	{
		APawn* Pawn = State->Controller->GetPawn();
		const FVector Target = State->Container->GetActorLocation() + FVector(-60.f, 0.f, 50.f);
		Pawn->TeleportTo(Target, Pawn->GetActorRotation());
	}, 0.0f);
	Step([]() {}, 0.5f);
	Tap(InputTestKeys::Keyboard(TEXT("IA_Interact")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UObject* HUD = State->GetHUD();
		TestTrue(TEXT("E at a container opens the inventory"), PC->IsInventoryOpened());
		TestTrue(TEXT("E at a container opens that container"), PC->GetOpenedItemsContainer() == State->Container.Get());
		TestTrue(TEXT("InventoryScreen shown"), IsWidgetShown(HUD, TEXT("InventoryScreen")));
		const UInventoryScreenWidget* Screen = GetScreen(HUD);
		TestTrue(TEXT("Container panel shown"), Screen && Screen->IsContainerShown());
		TestTrue(TEXT("Key hints name the container's commands"), Screen && Screen->GetKeyHints()->GetHints().Num() == 7);

		const UInventoryGridWidget* Grid = Screen ? Screen->GetContainerGrid() : nullptr;
		const int32 ExpectedItems = State->Container->InventoryComponent->GetNumItems();
		TestTrue(TEXT("Container has items"), ExpectedItems > 0);
		if (TestNotNull(TEXT("Container item grid widget"), Grid))
		{
			TestEqual(TEXT("Grid shows every container item"), Grid->GetNumDisplayedItems(), ExpectedItems);
		}
	});

	// 3a. Moving items between the container and the player inventory (server RPC path, standalone PIE).
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryComponent* ContainerInventory = State->Container->InventoryComponent;
		UInventoryComponent* PlayerInventory = PC->GetPawn()->FindComponentByClass<UInventoryComponent>();
		const UInventoryGridWidget* PlayerGrid = FindPawnInventoryGrid(State->World.Get());
		if (!TestNotNull(TEXT("Player has an inventory"), PlayerInventory) || !TestNotNull(TEXT("HUD has a player inventory grid"), PlayerGrid))
		{
			return;
		}
		State->NumContainerItems = ContainerInventory->GetNumItems();
		State->NumStartingItems = PlayerInventory->GetNumItems();
		TestEqual(TEXT("Player inventory starts with the starting loadout"), State->NumStartingItems, StartingItemsTest::Get().Num());
		TestEqual(TEXT("Player grid shows the starting loadout"), PlayerGrid->GetNumDisplayedItems(), State->NumStartingItems);

		UInventoryItem* First = ContainerInventory->GetPlacedItems()[0].Key;
		const FHhAxialCoord FreeCell = PlayerInventory->FindFreeLocation().Get(FHhAxialCoord(0, 0));
		TestNull(TEXT("Transfer target is a free player cell"), PlayerInventory->GetItemAt(FreeCell));
		PC->RequestTransferItem(ContainerInventory, First, PlayerInventory, FreeCell);
		TestEqual(TEXT("Transfer: item left the container"), ContainerInventory->GetNumItems(), State->NumContainerItems - 1);
		TestNotNull(TEXT("Transfer: item is in the free player cell"), PlayerInventory->GetItemAt(FreeCell));
		TestEqual(TEXT("Player grid shows the item"), PlayerGrid->GetNumDisplayedItems(), State->NumStartingItems + 1);
	});
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryComponent* ContainerInventory = State->Container->InventoryComponent;
		UInventoryComponent* PlayerInventory = PC->GetPawn()->FindComponentByClass<UInventoryComponent>();
		UInventoryUISubsystem* UISubsystem = PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		if (ContainerInventory->GetNumItems() == 0 || !TestNotNull(TEXT("UI subsystem"), UISubsystem))
		{
			return;
		}

		UInventoryItem* Selected = ContainerInventory->GetPlacedItems()[0].Key;
		UISubsystem->SelectItem(Selected);
		TestTrue(TEXT("Selected item is displayed by the info panel"), UISubsystem->GetDisplayedItem() == Selected);
		PC->TakeSelectedItem();
		TestEqual(TEXT("Take: player got the selected item"), PlayerInventory->GetNumItems(), State->NumStartingItems + 2);
		TestNull(TEXT("Take: the taken item is no longer selected"), UISubsystem->GetSelectedItem());

		PC->TakeAllFromOpenedContainer();
		TestEqual(TEXT("Take All: container is empty"), ContainerInventory->GetNumItems(), 0);
		TestEqual(TEXT("Take All: player has every item"), PlayerInventory->GetNumItems(), State->NumStartingItems + State->NumContainerItems);
	});

	// E sends the displayed item to the other grid and back (R-S8); it no longer closes the screen, Tab does.
	Step([State]()
	{
		UInventoryComponent* PlayerInventory = State->Controller->GetPawn()->FindComponentByClass<UInventoryComponent>();
		State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->SetHoveredItem(PlayerInventory->GetPlacedItems()[0].Key);
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_InventoryTake")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryComponent* ContainerInventory = State->Container->InventoryComponent;
		TestTrue(TEXT("E keeps the inventory open"), PC->IsInventoryOpened());
		if (TestEqual(TEXT("E sent the hovered item to the container"), ContainerInventory->GetNumItems(), 1))
		{
			PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->SetHoveredItem(ContainerInventory->GetPlacedItems()[0].Key);
		}
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_InventoryTake")));
	Step([this, State]() { TestEqual(TEXT("E brought it back"), State->Container->InventoryComponent->GetNumItems(), 0); });
	// WASD moves the cursor, not the character (R-S9).
	Step([State]() { State->SavedLocation = State->Controller->GetPawn()->GetActorLocation(); }, 0.0f);
	Tap(EKeys::D);
	Step([this, State]()
	{
		TestTrue(TEXT("D activates the cursor"), State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->IsCursorActive());
		TestTrue(TEXT("D does not walk"), FVector::Dist2D(State->Controller->GetPawn()->GetActorLocation(), State->SavedLocation) < 1.f);
	});
	Tap(EKeys::A);
	// Holding Delete destroys an item of the player's inventory (R-S11); a tap does not.
	Step([State]()
	{
		UInventoryUISubsystem* UI = State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		UInventoryComponent* PlayerInventory = State->Controller->GetPawn()->FindComponentByClass<UInventoryComponent>();
		State->NumItemsBeforeDestroy = PlayerInventory->GetNumItems();
		UI->SetCursorActive(false);
		// Not the one in the centre: the gamepad steps below need it.
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : PlayerInventory->GetPlacedItems())
		{
			if (!(Placed.Value == FHhAxialCoord(0, 0)))
			{
				UI->SetHoveredItem(Placed.Key);
			}
		}
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_InventoryDestroy")));
	Step([this, State]()
	{
		TestEqual(TEXT("A tap destroys nothing"), State->Controller->GetPawn()->FindComponentByClass<UInventoryComponent>()->GetNumItems(), State->NumItemsBeforeDestroy);
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_InventoryDestroy")), IE_Pressed);
	});
	Step([this, State]()
	{
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_InventoryDestroy")), IE_Released);
		TestEqual(TEXT("Holding Delete destroys the item"), State->Controller->GetPawn()->FindComponentByClass<UInventoryComponent>()->GetNumItems(), State->NumItemsBeforeDestroy - 1);
		--State->NumStartingItems; // the counts below are without it
	}, 1.2f);

	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		TestFalse(TEXT("Tab closes the inventory"), PC->IsInventoryOpened());
		TestNull(TEXT("Tab closes the container"), PC->GetOpenedItemsContainer());
		const UInventoryScreenWidget* Screen = GetScreen(State->GetHUD());
		TestTrue(TEXT("Container panel hidden"), Screen && !Screen->IsContainerShown());
	});

	// 3b. The server refuses transfers into a container the pawn is not next to.
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		AItemsContainer* Container = State->Container.Get();
		UInventoryComponent* PlayerInventory = PC->GetPawn()->FindComponentByClass<UInventoryComponent>();
		if (PlayerInventory->GetNumItems() == 0)
		{
			return;
		}

		const FVector ContainerLocation = Container->GetActorLocation();
		Container->SetActorLocation(ContainerLocation + FVector(20000.f, 0.f, 0.f));
		TestFalse(TEXT("Far container is not accessible"), PC->CanAccessInventory(Container->InventoryComponent));
		TestTrue(TEXT("Own inventory is accessible"), PC->CanAccessInventory(PlayerInventory));

		const int32 Before = PlayerInventory->GetNumItems();
		PC->RequestTransferItem(PlayerInventory, PlayerInventory->GetPlacedItems()[0].Key, Container->InventoryComponent, FHhAxialCoord(0, 0));
		TestEqual(TEXT("Transfer into a far container is rejected"), PlayerInventory->GetNumItems(), Before);
		TestEqual(TEXT("Far container stays empty"), Container->InventoryComponent->GetNumItems(), 0);
		Container->SetActorLocation(ContainerLocation);
	});

	// 3c. Gamepad: X interacts, the D-pad moves the cursor, A picks up / puts down, RB switches grids, Y takes all,
	//     B closes; View toggles the inventory. The player now holds every item, the container is empty.
	Step([]() {}, 0.5f); // let the interaction overlap see the container again
	Tap(InputTestKeys::Gamepad(TEXT("IA_Interact")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryUISubsystem* UI = PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		TestTrue(TEXT("Gamepad X at a container opens the inventory"), PC->IsInventoryOpened());
		TestTrue(TEXT("Gamepad X at a container opens that container"), PC->GetOpenedItemsContainer() == State->Container.Get());
		TestTrue(TEXT("Cursor starts in the player's inventory"),
			UInventoryComponent::FindInventory(UI->GetCursorContainer()) == PC->GetPawn()->FindComponentByClass<UInventoryComponent>());
		TestTrue(TEXT("Cursor starts in the centre"), UI->GetCursorLocation() == FHhAxialCoord(0, 0));
	});
	Tap(EKeys::Gamepad_DPad_Right);
	Step([this, State]()
	{
		UInventoryUISubsystem* UI = State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		TestTrue(TEXT("D-pad right moves the cursor to (1,0)"), UI->GetCursorLocation() == FHhAxialCoord(1, 0));
		TestTrue(TEXT("D-pad activates the cursor"), UI->IsCursorActive());
		const UInventoryGridWidget* PlayerGrid = FindPawnInventoryGrid(State->World.Get());
		if (TestNotNull(TEXT("Player grid"), PlayerGrid))
		{
			TestEqual(TEXT("Player grid draws the cursor"), PlayerGrid->GetSlateGrid()->GetCellHighlight(FHhAxialCoord(1, 0)), EInventoryCellHighlight::Cursor);
		}
	});
	Tap(EKeys::Gamepad_DPad_Left);
	Tap(InputTestKeys::Gamepad(TEXT("IA_InventoryConfirm")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryUISubsystem* UI = PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		UInventoryComponent* PlayerInventory = PC->GetPawn()->FindComponentByClass<UInventoryComponent>();
		TestTrue(TEXT("Gamepad A selects the item under the cursor"),
			UI->GetSelectedItem() && UI->GetSelectedItem() == PlayerInventory->GetItemAt(FHhAxialCoord(0, 0)));
		TestEqual(TEXT("The focused item starts unrotated"), PlayerInventory->GetItemAt(FHhAxialCoord(0, 0))->GetRotation(), 0);
	});
	// Q / RT rotate the focused item a step clockwise (power grid R3; server RPC path).
	Tap(InputTestKeys::Keyboard(TEXT("IA_InventoryRotate")));
	Step([this, State]()
	{
		UInventoryComponent* PlayerInventory = State->Controller->GetPawn()->FindComponentByClass<UInventoryComponent>();
		TestEqual(TEXT("Q rotates the focused item"), PlayerInventory->GetItemAt(FHhAxialCoord(0, 0))->GetRotation(), 1);
	});
	Tap(InputTestKeys::Gamepad(TEXT("IA_InventoryRotate")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryComponent* PlayerInventory = PC->GetPawn()->FindComponentByClass<UInventoryComponent>();
		TestEqual(TEXT("Gamepad RT rotates it again"), PlayerInventory->GetItemAt(FHhAxialCoord(0, 0))->GetRotation(), 2);
		TestTrue(TEXT("Rotating keeps the selection"), PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->GetSelectedItem() != nullptr);
	});
	Tap(EKeys::Gamepad_RightShoulder);
	Tap(InputTestKeys::Gamepad(TEXT("IA_InventoryConfirm")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		UInventoryUISubsystem* UI = PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		UInventoryComponent* PlayerInventory = PC->GetPawn()->FindComponentByClass<UInventoryComponent>();
		TestTrue(TEXT("RB moves the cursor to the container"), UInventoryComponent::FindInventory(UI->GetCursorContainer()) == State->Container->InventoryComponent);
		TestEqual(TEXT("Gamepad A puts the selected item into the container"), State->Container->InventoryComponent->GetNumItems(), 1);
		TestNotNull(TEXT("...at the cursor cell"), State->Container->InventoryComponent->GetItemAt(FHhAxialCoord(0, 0)));
		TestEqual(TEXT("Player gave one item away"), PlayerInventory->GetNumItems(), State->NumStartingItems + State->NumContainerItems - 1);
		TestNull(TEXT("Nothing selected after the move"), UI->GetSelectedItem());
		TestFalse(TEXT("Gamepad A did not jump (inventory input has priority)"), PC->GetPawn()->GetMovementComponent()->IsFalling());

		UInventoryItem* Moved = State->Container->InventoryComponent->GetItemAt(FHhAxialCoord(0, 0));
		if (!Moved)
		{
			return;
		}
		TestEqual(TEXT("The rotation travels with the item (R3a)"), Moved->GetRotation(), 2);

		// The server refuses to rotate items of a container the pawn is not next to.
		AItemsContainer* Container = State->Container.Get();
		const FVector ContainerLocation = Container->GetActorLocation();
		Container->SetActorLocation(ContainerLocation + FVector(20000.f, 0.f, 0.f));
		PC->RequestRotateItem(Container->InventoryComponent, Moved);
		TestEqual(TEXT("Rotating in a far container is rejected"), Moved->GetRotation(), 2);
		Container->SetActorLocation(ContainerLocation);
		PC->RequestRotateItem(Container->InventoryComponent, Moved, -1);
		TestEqual(TEXT("Rotating in the opened container works, also counter-clockwise"), Moved->GetRotation(), 1);
	});
	Tap(InputTestKeys::Gamepad(TEXT("IA_InventoryTakeAll")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		TestEqual(TEXT("Gamepad Y takes all"), State->Container->InventoryComponent->GetNumItems(), 0);
		TestEqual(TEXT("Player has every item again"), PC->GetPawn()->FindComponentByClass<UInventoryComponent>()->GetNumItems(), State->NumStartingItems + State->NumContainerItems);
	});
	Tap(InputTestKeys::Gamepad(TEXT("IA_InventoryCancel")));
	Step([this, State]()
	{
		ATypicalShooterPlayerController* PC = State->Controller.Get();
		TestFalse(TEXT("Gamepad B with nothing selected closes the inventory"), PC->IsInventoryOpened());
		TestNull(TEXT("...and the container"), PC->GetOpenedItemsContainer());
		TestNull(TEXT("Closed inventory: no cursor"), PC->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->GetCursorContainer());
	});
	Tap(InputTestKeys::Gamepad(TEXT("IA_ToggleInventory")));
	Step([this, State]() { TestTrue(TEXT("Gamepad View opens the inventory"), State->Controller->IsInventoryOpened()); });
	Tap(InputTestKeys::Gamepad(TEXT("IA_ToggleInventory")));
	Step([this, State]() { TestFalse(TEXT("Gamepad View closes the inventory"), State->Controller->IsInventoryOpened()); });

	// 4. Movement and jump work with the inventory closed.
	Step([State]() { State->SavedLocation = State->Controller->GetPawn()->GetActorLocation(); }, 0.0f);
	Step([State]() { State->SendKey(EKeys::W, IE_Pressed); }, 0.0f);
	Step([State]() { State->SendKey(EKeys::W, IE_Released); }, 0.5f);
	Step([this, State]()
	{
		const FVector Now = State->Controller->GetPawn()->GetActorLocation();
		TestTrue(FString::Printf(TEXT("W moves the character (moved %.1f)"), FVector::Dist2D(Now, State->SavedLocation)),
			FVector::Dist2D(Now, State->SavedLocation) > 20.f);
		State->SavedLocation = Now;
	}, 0.1f);
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Jump")), IE_Pressed); }, 0.0f);
	Step([this, State]()
	{
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Jump")), IE_Released);
		const float Rise = State->Controller->GetPawn()->GetActorLocation().Z - State->SavedLocation.Z;
		TestTrue(FString::Printf(TEXT("SpaceBar jumps (rose %.1f)"), Rise), Rise > 5.f);
	}, 0.2f);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
