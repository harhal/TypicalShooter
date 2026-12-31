// PIE scenario of the inventory screen's look (InventoryUI R-S1 - R-S5): with and without a container, with closed areas
// and fully opened. The grid keeps its place and size in all of them. Saves screenshots for a visual check (rendering
// editors only): Saved/Screenshots/WindowsEditor/InventoryScreen_Locked / _Container / _Full / _Build / _BuildUpgrade / _Carried / _FullContainer.png and the
// same alone at full HD: ..._1080.png.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Items/ItemTags.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "ImageUtils.h"
#include "InputKeyEventArgs.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "InventoryStacks.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "Items/GameItemSettings.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootGenerator.h"
#include "Loot/LootRarity.h"
#include "ItemsContainer.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Shop/JunkItems.h"
#include "Slate/WidgetRenderer.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "TypicalShooterPlayerController.h"
#include "UI/InventoryUISubsystem.h"
#include "UI/ItemGrid/ItemGridFeed.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Slate/InventoryScreen.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "UI/Widget/InventoryItemInfoWidget.h"
#include "UI/Slate/InventoryItemInfo.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "UnrealClient.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

namespace InventoryScreenFlowTest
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

		const UInventoryScreenWidget* GetScreen() const
		{
			for (TObjectIterator<UInventoryScreenWidget> It; It; ++It)
			{
				if (It->GetWorld() == World.Get() && It->GetCachedWidget().IsValid())
				{
					return *It;
				}
			}
			return nullptr;
		}

		UInventoryComponent* GetInventory() const { return Character->FindComponentByClass<UInventoryComponent>(); }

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

namespace InventoryScreenFlowTest
{
	/** Draws the screen alone at 1920x1080, whatever the size of the editor's viewport. */
	void SaveFullHd(const UInventoryScreenWidget& Screen, const FString& Name)
	{
		if (!FApp::CanEverRender())
		{
			return;
		}
		const FVector2D Size(1920.f, 1080.f);
		const TStrongObjectPtr<UTextureRenderTarget2D> Target(FWidgetRenderer::CreateTargetFor(Size, TF_Bilinear, true));
		FWidgetRenderer Renderer(false); // the image is converted to sRGB when saved
		for (int32 Frame = 0; Frame < 3; ++Frame) // the layout follows the size a frame later
		{
			Renderer.DrawWidget(Target.Get(), Screen.GetSlateScreen().ToSharedRef(), Size, 0.1f);
		}
		FImage Image;
		if (FImageUtils::GetRenderTargetImage(Target.Get(), Image))
		{
			FImageUtils::SaveImageByExtension(*(FPaths::ScreenShotDir() / Name + TEXT(".png")), Image);
		}
	}
}

namespace InventoryScreenFlowTest
{
	/** Game items as rare loot, each laid where the grid says that it works. */
	void BuildGauss(FAutomationTestBase& Test, UInventoryComponent& Inventory)
	{
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Inventory.GetPlacedItems())
		{
			Inventory.RemoveItem(Placed.Key);
		}
		const ULootRarity* Rare = LoadObject<ULootRarity>(nullptr, TEXT("/Game/Items/Rarities/Common/Common/Common/DA_Rarity_Rare.DA_Rarity_Rare"));
		FItemGridFeed Feed([]() {});
		Feed.Follow(&Inventory);
		for (const TCHAR* Name : { TEXT("Gauss"), TEXT("Rockets"), TEXT("PowerCell"), TEXT("Radiator"), TEXT("Shield"), TEXT("SoulContract"), TEXT("Soul"), TEXT("Splitter") })
		{
			const UItemDefinition* Definition = LoadObject<UItemDefinition>(nullptr,
				*FString::Printf(TEXT("/Game/Items/Definitions/Common/Common/Common/DA_Item_%s.DA_Item_%s"), Name, Name));
			UInventoryItem* Item = Definition ? LootGenerator::Generate(*Definition, { 3, 1, Rare }).ManifestItem(&Inventory) : nullptr;
			const TArray<FHhAxialCoord> Fits = Item ? ItemGridDisplay::FindFits(Feed.Get(), *Item) : TArray<FHhAxialCoord>();
			const FHhAxialCoord* Free = Fits.FindByPredicate([&Inventory](const FHhAxialCoord& Location) { return !Inventory.GetItemAt(Location); });
			if (Test.TestNotNull(FString::Printf(TEXT("There is a place for %s"), Name), Free))
			{
				Inventory.AddItem(Item, *Free);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInventoryScreenFlowTest, "TypicalShooter.Inventory.ScreenFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInventoryScreenFlowTest::RunTest(const FString& Parameters)
{
	using namespace InventoryScreenFlowTest;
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

	const TSharedRef<FVector2D> GridPosition = MakeShared<FVector2D>(FVector2D::ZeroVector);
	// Checks that the player's grid stays where it was, then takes a picture.
	auto Look = [this, State, GridPosition, Step](const TCHAR* Name, const bool bContainer, const bool bAllOpen)
	{
		Step([this, State, GridPosition, Name, bContainer, bAllOpen]()
		{
			const UInventoryScreenWidget* Screen = State->GetScreen();
			if (!TestNotNull(TEXT("BP_HUD holds the screen"), Screen) || !TestTrue(TEXT("The screen is open"), Screen->IsVisible()))
			{
				return;
			}
			TestEqual(FString::Printf(TEXT("%s: container panel"), Name), Screen->IsContainerShown(), bContainer);
			const TSharedPtr<SInventoryGrid> Grid = Screen->GetPlayerGrid()->GetSlateGrid();
			const UInventorySlotLayout* Layout = State->GetInventory()->GetSlotLayout();
			if (!TestNotNull(TEXT("The player's inventory has slots"), Layout))
			{
				return;
			}
			TestEqual(FString::Printf(TEXT("%s: every area is drawn"), Name), Grid->GetShownRadius(), Layout->Radius);
			TestFalse(FString::Printf(TEXT("%s: the central area is open"), Name), Grid->IsLockedCell(FHhAxialCoord(0, 0)));
			TestEqual(FString::Printf(TEXT("%s: the last area is open"), Name), !Grid->IsLockedCell(Layout->Slots.Last().Location), bAllOpen);
			const FVector2D Position(Grid->GetTickSpaceGeometry().GetAbsolutePosition());
			if (GridPosition->IsZero())
			{
				*GridPosition = Position;
			}
			TestTrue(FString::Printf(TEXT("%s: the grid does not move"), Name), Position.Equals(*GridPosition, 1.f));
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("InventoryScreen_%s"), Name), true, false);
		}, 1.f);
		Step([State, Name]()
		{
			if (const UInventoryScreenWidget* Screen = State->GetScreen())
			{
				SaveFullHd(*Screen, FString::Printf(TEXT("InventoryScreen_%s_1080"), Name));
			}
		}, 1.f); // after the screenshot was taken
	};

	Step([this, State]()
	{
		State->Controller->OpenInventory();
		if (UInventoryComponent* Inventory = State->GetInventory(); TestNotNull(TEXT("The player has an inventory"), Inventory) && Inventory->GetNumItems() > 0)
		{
			State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->SetHoveredItem(Inventory->GetPlacedItems()[0].Key);
		}
	}, 1.f);
	Look(TEXT("Locked"), false, false);
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_InventoryDestroy")), IE_Pressed); });
	Step([this, State]()
	{
		if (const UInventoryScreenWidget* Screen = State->GetScreen())
		{
			const float Progress = Screen->GetPlayerGrid()->GetSlateGrid()->GetDestroyProgress();
			TestTrue(FString::Printf(TEXT("Holding Delete fills the item's cell (%.2f)"), Progress), Progress > 0.f && Progress < 1.f);
			SaveFullHd(*Screen, TEXT("InventoryScreen_Destroying_1080"));
		}
		State->SendKey(InputTestKeys::Keyboard(TEXT("IA_InventoryDestroy")), IE_Released);
	}, 0.4f);
	Step([State]()
	{
		const UInventorySlotLayout* Layout = State->GetInventory()->GetSlotLayout();
		for (int32 Area = 0; Layout && Area < Layout->Slots.Num(); ++Area)
		{
			State->GetInventory()->OpenArea(Area);
		}
		// Stacks for the pictures: a full one, one more unit, another kind.
		const int32 Limit = GameItems::MakeJunk(ItemTags::Item_Kind_Bone).GetFragmentOfType<FStack_ItemFragment>()->MaxCount;
		for (int32 Index = 0; Index <= Limit; ++Index)
		{
			InventoryStacks::Add(*State->GetInventory(), GameItems::MakeJunk(ItemTags::Item_Kind_Bone));
		}
		InventoryStacks::Add(*State->GetInventory(), GameItems::MakeJunk(ItemTags::Item_Kind_Blood));
		InventoryStacks::Add(*State->GetInventory(), GameItems::MakeJunk(ItemTags::Item_Kind_Blood));
	});
	Look(TEXT("Full"), false, true);
	auto Point = [Step, State](const int32 Index)
	{
		Step([State, Index]()
		{
			const TArray<TPair<UInventoryItem*, FHhAxialCoord>> Placed = State->GetInventory()->GetPlacedItems();
			State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->SetHoveredItem(Placed.IsValidIndex(Index) ? Placed[Index].Key : nullptr);
		});
	};
	Step([this, State]() { BuildGauss(*this, *State->GetInventory()); });
	Point(0);
	Look(TEXT("Build"), false, true);
	Point(1);
	Look(TEXT("BuildUpgrade"), false, true);
	Step([this, State]()
	{
		UInventoryItem* Radiator = State->GetInventory()->AddItem(LoadObject<UItemDefinition>(nullptr, TEXT("/Game/Items/Definitions/Common/Common/Common/DA_Item_Radiator.DA_Item_Radiator"))->Manifest, FHhAxialCoord(0, 4));
		State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->SelectItem(Radiator);
		SInventoryGrid& Grid = *State->GetScreen()->GetPlayerGrid()->GetSlateGrid();
		const TArray<FHhAxialCoord> Fits = ItemGridDisplay::FindFits(Grid.GetItemGrid(), *Radiator);
		TestTrue(TEXT("The picked up radiator lights the cells where it works"), !Fits.IsEmpty() && Grid.GetCellHighlight(Fits[0]) == EInventoryCellHighlight::Fits);
		Grid.SetHoveredCell(Fits.IsEmpty() ? TOptional<FHhAxialCoord>() : Fits[0]);
		TestTrue(TEXT("... and over one of them the panel tells what changes"), State->GetScreen()->GetItemInfo()->GetSlateInfo()->GetBuildInfo().Compared.Num() == 1);
		// The cursor, unlike the mouse, stays where it is for the picture: on the item under the gun.
		UInventoryUISubsystem* UI = State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>();
		UI->SetCursorActive(true);
		UI->MoveCursor(FVector2D(0.0, -1.0));
	});
	Look(TEXT("Carried"), false, true);
	Step([this, State]()
	{
		State->Controller->CloseInventory();
		TActorIterator<AItemsContainer> It(State->World.Get());
		if (TestTrue(TEXT("A level container exists"), static_cast<bool>(It)))
		{
			State->Container = *It;
			State->Character->TeleportTo(It->GetActorLocation() + FVector(-60.f, 0.f, 50.f), State->Character->GetActorRotation());
		}
	});
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Pressed); }, 1.f);
	Step([State]() { State->SendKey(InputTestKeys::Keyboard(TEXT("IA_Interact")), IE_Released); }, 0.1f);
	Look(TEXT("FullContainer"), true, true);
	Step([State]() { State->GetInventory()->SetSlots(State->GetInventory()->GetSlotLayout(), { 0 }); });
	Step([State]() { State->Controller->GetLocalPlayer()->GetSubsystem<UInventoryUISubsystem>()->SelectItem(nullptr); });
	Point(0);
	Look(TEXT("Container"), true, false);

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
