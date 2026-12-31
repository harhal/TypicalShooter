// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Widget/InventoryGridWidget.h"

#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemsContainer.h"
#include "TypicalShooterPlayerController.h"
#include "TypicalShooter.h"
#include "UI/InventoryUISubsystem.h"
#include "UI/ItemGrid/ItemCarrySubsystem.h"
#include "UI/ItemsContainer/ItemsContainer_Presenter.h"
#include "UI/Slate/ContainerCaption.h"
#include "Widgets/SBoxPanel.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Style/HudStyle.h"

void UInventoryGridWidget::AssignPresenter(UItemsContainer_Presenter* InPresenter)
{
	if (Presenter == InPresenter)
	{
		return;
	}

	UnbindPresenterEvents();
	if (Presenter)
	{
		Presenter->SetView(nullptr);
	}

	Presenter = InPresenter;
	if (Presenter && SlateGrid.IsValid())
	{
		Presenter->SetView(SlateGrid);
	}
	BindPresenterEvents();
	SyncSelection();
}

int32 UInventoryGridWidget::GetNumDisplayedItems() const
{
	return SlateGrid.IsValid() ? SlateGrid->GetNumItemViews() : 0;
}

void UInventoryGridWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);

	if (UInventoryUISubsystem* UISubsystem = GetUISubsystem())
	{
		UISubsystem->OnSelectionChanged.Remove(SelectionChangedHandle);
		UISubsystem->OnDestroyHoldChanged.Remove(DestroyHoldHandle);
	}
	SelectionChangedHandle.Reset();
	DestroyHoldHandle.Reset();
	if (UItemCarrySubsystem* Carry = GetCarry())
	{
		Carry->OnChanged.RemoveAll(this);
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->OnPossessedPawnChanged.RemoveDynamic(this, &UInventoryGridWidget::HandlePossessedPawnChanged);
		if (ATypicalShooterPlayerController* ShooterPC = Cast<ATypicalShooterPlayerController>(PC))
		{
			ShooterPC->GetOpenedItemsContainerChangedDelegate().Remove(OpenedContainerChangedHandle);
		}
	}
	OpenedContainerChangedHandle.Reset();

	if (Presenter)
	{
		Presenter->SetView(nullptr);
	}
	SlateGrid.Reset();
}

TSharedRef<SWidget> UInventoryGridWidget::RebuildWidget()
{
	CellBrush = HudStyle::CellBrush();
	SlateGrid = SNew(SInventoryGrid) // cell / highlight colours default to the HUD style palette
		.HexSize(HexSize)
		.FitToSize(bFitToSize)
		.GridRadius(PreviewGridRadius)
		.CellBrush(CellBrush.GetResourceObject() ? &CellBrush : nullptr);

	if (UInventoryUISubsystem* UISubsystem = GetUISubsystem(); UISubsystem && !SelectionChangedHandle.IsValid())
	{
		SelectionChangedHandle = UISubsystem->OnSelectionChanged.AddUObject(this, &UInventoryGridWidget::SyncSelection);
		DestroyHoldHandle = UISubsystem->OnDestroyHoldChanged.AddUObject(this, &UInventoryGridWidget::SyncDestroyHold);
	}

	if (UItemCarrySubsystem* Carry = GetCarry(); Carry && !Carry->OnChanged.IsBoundToObject(this))
	{
		Carry->OnChanged.AddUObject(this, &UInventoryGridWidget::SyncCarriedItem);
	}

	if (bShowOwningPawnInventory)
	{
		BindOwningPawnInventory();
	}
	if (bShowOpenedContainer)
	{
		BindOpenedContainer();
	}

	if (Presenter)
	{
		Presenter->SetView(SlateGrid);
	}
	SyncSelection();
	SyncCarriedItem();

	// The caption sits over the grid, outside it: the grid's geometry stays the cells' (LevelStructures D2).
	TSharedRef<SContainerCaption> Caption = SNew(SContainerCaption);
	Caption->SetCaption(SlateGrid->GetCaption());
	SlateGrid->OnCaptionChanged.AddSP(Caption, &SContainerCaption::SetCaption);
	const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			Caption
		];
	SVerticalBox::FScopedWidgetSlotArguments GridSlot = Box->AddSlot();
	if (!bFitToSize)
	{
		GridSlot.AutoHeight(); // otherwise the grid gets all the space left and fits itself into it
	}
	GridSlot[SlateGrid.ToSharedRef()];
	return Box;
}

void UInventoryGridWidget::BindOwningPawnInventory()
{
	APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: no owning player, cannot follow the pawn inventory"), *GetName());
		return;
	}
	PC->OnPossessedPawnChanged.AddUniqueDynamic(this, &UInventoryGridWidget::HandlePossessedPawnChanged);
	ShowPawnInventory(PC->GetPawn());
}

void UInventoryGridWidget::BindOpenedContainer()
{
	ATypicalShooterPlayerController* PC = Cast<ATypicalShooterPlayerController>(GetOwningPlayer());
	if (!PC)
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: no owning shooter player, cannot follow the opened container"), *GetName());
		return;
	}
	if (!OpenedContainerChangedHandle.IsValid())
	{
		OpenedContainerChangedHandle = PC->GetOpenedItemsContainerChangedDelegate().AddUObject(this, &UInventoryGridWidget::ShowContainer);
	}
	ShowContainer(PC->GetOpenedItemsContainer());
}

void UInventoryGridWidget::ShowContainer(AItemsContainer* Container)
{
	if (!Container)
	{
		return;
	}
	if (!Container->HasPersonalContents())
	{
		AssignPresenter(UItemsContainer_Presenter::CreatePresenter(Container));
		return;
	}
	// Empty until the player's contents arrive: the container is reported once more then.
	UInventoryComponent* Contents = Container->GetInventoryFor(GetOwningPlayer());
	AssignPresenter(Contents ? UItemsContainer_Presenter::CreatePresenter(Contents) : nullptr);
}

void UInventoryGridWidget::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	ShowPawnInventory(NewPawn);
}

void UInventoryGridWidget::ShowPawnInventory(APawn* Pawn)
{
	UInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: showing inventory of pawn %s (%s)"), *GetName(), *GetNameSafe(Pawn), *GetNameSafe(Inventory));
	if (!Inventory)
	{
		AssignPresenter(nullptr);
		return;
	}
	if (Presenter && Presenter->GetModel().GetObject() == Inventory)
	{
		return;
	}
	AssignPresenter(UItemsContainer_Presenter::CreatePresenter(Inventory));
}

UInventoryUISubsystem* UInventoryGridWidget::GetUISubsystem() const
{
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UInventoryUISubsystem>() : nullptr;
}

UItemCarrySubsystem* UInventoryGridWidget::GetCarry() const
{
	const ULocalPlayer* LocalPlayer = GetOwningLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UItemCarrySubsystem>() : nullptr;
}

void UInventoryGridWidget::SyncCarriedItem()
{
	const UItemCarrySubsystem* Carry = GetCarry();
	if (SlateGrid && Carry)
	{
		SlateGrid->SetCarriedItem(Carry->GetItem());
	}
}

void UInventoryGridWidget::HandleItemDragged(UInventoryItem* Item)
{
	if (UItemCarrySubsystem* Carry = GetCarry())
	{
		Carry->SetDragged(Item);
	}
}

void UInventoryGridWidget::HandleCellPointed(const TOptional<FHhAxialCoord>& Cell)
{
	const UInventoryComponent* GridInventory = Presenter ? UInventoryComponent::FindInventory(Presenter->GetModel().GetObject()) : nullptr;
	if (UItemCarrySubsystem* Carry = GetCarry(); Carry && GridInventory)
	{
		Carry->SetPointedCell(GridInventory, Cell);
	}
}

void UInventoryGridWidget::BindPresenterEvents()
{
	if (!Presenter)
	{
		return;
	}
	Presenter->OnItemHovered.AddUObject(this, &UInventoryGridWidget::HandleItemHovered);
	Presenter->OnItemDragged.AddUObject(this, &UInventoryGridWidget::HandleItemDragged);
	Presenter->OnCellPointed.AddUObject(this, &UInventoryGridWidget::HandleCellPointed);
	Presenter->OnCellClicked.AddUObject(this, &UInventoryGridWidget::HandleCellClicked);
	Presenter->OnCellDoubleClicked.AddUObject(this, &UInventoryGridWidget::HandleCellDoubleClicked);
	Presenter->OnItemViewRemoved.AddUObject(this, &UInventoryGridWidget::HandleItemViewRemoved);
}

void UInventoryGridWidget::UnbindPresenterEvents()
{
	if (!Presenter)
	{
		return;
	}
	Presenter->OnItemHovered.RemoveAll(this);
	Presenter->OnItemDragged.RemoveAll(this);
	Presenter->OnCellPointed.RemoveAll(this);
	Presenter->OnCellClicked.RemoveAll(this);
	Presenter->OnCellDoubleClicked.RemoveAll(this);
	Presenter->OnItemViewRemoved.RemoveAll(this);
}

void UInventoryGridWidget::SyncSelection()
{
	if (!SlateGrid.IsValid())
	{
		return;
	}
	const UInventoryUISubsystem* UISubsystem = GetUISubsystem();
	const UInventoryItem* Selected = UISubsystem ? UISubsystem->GetSelectedItem() : nullptr;
	SlateGrid->SetSelectedSlot(Presenter && Selected ? Presenter->GetSlotOfItem(Selected) : FGuid());

	// The cursor container may be given as the component or its actor (same for the presenter's model).
	const UInventoryComponent* GridInventory = Presenter ? UInventoryComponent::FindInventory(Presenter->GetModel().GetObject()) : nullptr;
	const bool bCursorHere = UISubsystem && UISubsystem->IsCursorActive() && GridInventory
		&& UInventoryComponent::FindInventory(UISubsystem->GetCursorContainer()) == GridInventory;
	SlateGrid->SetCursorCell(bCursorHere ? TOptional<FHhAxialCoord>(UISubsystem->GetCursorLocation()) : TOptional<FHhAxialCoord>());
}

void UInventoryGridWidget::SyncDestroyHold()
{
	const UInventoryUISubsystem* UISubsystem = GetUISubsystem();
	if (SlateGrid.IsValid() && Presenter && UISubsystem)
	{
		const FHoldToDestroy& Hold = UISubsystem->GetDestroyHold();
		SlateGrid->SetDestroyProgress(Presenter->GetSlotOfItem(Hold.GetItem()), Hold.GetProgress());
	}
}

void UInventoryGridWidget::HandleItemHovered(UInventoryItem* Item)
{
	if (UInventoryUISubsystem* UISubsystem = GetUISubsystem())
	{
		// Hover changes only come from the mouse moving: it takes over from the gamepad / keyboard cursor.
		UISubsystem->SetCursorActive(false);

		// Leaving an item only clears the hover this grid set; another grid may already hover a new one.
		if (Item || (Presenter && Presenter->GetSlotOfItem(UISubsystem->GetHoveredItem()).IsValid()))
		{
			UISubsystem->SetHoveredItem(Item);
		}
	}
}

void UInventoryGridWidget::HandleCellClicked(const FHhAxialCoord& Location)
{
	if (UInventoryUISubsystem* UISubsystem = GetUISubsystem(); UISubsystem && Presenter)
	{
		UISubsystem->ConfirmAtCell(Presenter->GetModel().GetObject(), Location);
	}
}

void UInventoryGridWidget::HandleCellDoubleClicked(const FHhAxialCoord& Location)
{
	UInventoryUISubsystem* UISubsystem = GetUISubsystem();
	const UInventoryComponent* Inventory = Presenter ? UInventoryComponent::FindInventory(Presenter->GetModel().GetObject()) : nullptr;
	if (UISubsystem && Inventory && !UISubsystem->QuickTransfer(Inventory->GetItemAt(Location)))
	{
		// Nowhere to send it: just the second click of two.
		HandleCellClicked(Location);
	}
}

void UInventoryGridWidget::HandleItemViewRemoved(UInventoryItem* Item)
{
	if (UInventoryUISubsystem* UISubsystem = GetUISubsystem())
	{
		UISubsystem->ForgetItem(Item);
	}
}
