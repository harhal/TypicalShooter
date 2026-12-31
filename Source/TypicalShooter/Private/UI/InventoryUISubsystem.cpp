// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/InventoryUISubsystem.h"

#include "HhGridFunctions.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "InventoryStacks.h"
#include "InventoryLayout.h"
#include "UI/InventoryUISettings.h"
#include "UI/ItemsContainer/ItemsContainer_Model.h"

void UInventoryUISubsystem::SetHoveredItem(UInventoryItem* Item)
{
	if (HoveredItem.Get() == Item)
	{
		return;
	}
	HoveredItem = Item;
	NotifyChanged();
}

void UInventoryUISubsystem::SelectItem(UInventoryItem* Item)
{
	UInventoryItem* NewSelection = SelectedItem.Get() == Item ? nullptr : Item;
	if (SelectedItem.Get() == NewSelection)
	{
		return;
	}
	SelectedItem = NewSelection;
	NotifyChanged();
}

void UInventoryUISubsystem::ForgetItem(const UInventoryItem* Item)
{
	if (!Item)
	{
		return;
	}

	bool bChanged = false;
	if (HoveredItem.Get() == Item)
	{
		HoveredItem.Reset();
		bChanged = true;
	}
	if (SelectedItem.Get() == Item)
	{
		SelectedItem.Reset();
		bChanged = true;
	}
	if (bChanged)
	{
		NotifyChanged();
	}
}

UInventoryItem* UInventoryUISubsystem::GetDisplayedItem() const
{
	if (UInventoryItem* Selected = SelectedItem.Get())
	{
		return Selected;
	}
	return IsCursorActive() ? GetItemAtCursor() : HoveredItem.Get();
}

void UInventoryUISubsystem::NotifyChanged()
{
	OnSelectionChanged.Broadcast();
	OnDisplayedItemChanged.Broadcast(GetDisplayedItem());
}

// --- Gamepad / keyboard cursor ----------------------------------------------------------------------------------------

namespace InventoryUISubsystemPrivate
{
	bool IsInBounds(const IItemsContainer_Model* Model, const FHhAxialCoord& Location)
	{
		return Model && Model->IsLocationInBounds(Location);
	}

	UInventoryItem* FindItemAt(const IItemsContainer_Model& Model, const FHhAxialCoord& Location)
	{
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Model.GetPlacedItems())
		{
			if (Placed.Value == Location)
			{
				return Placed.Key;
			}
		}
		return nullptr;
	}

	/** The open cell on the side Step comes from, in the row nearest to Row. */
	FHhAxialCoord FindEntryCell(const IItemsContainer_Model& Model, const int32 Row, const int32 Step)
	{
		TOptional<FHhAxialCoord> Best;
		const auto GetRank = [Row, Step](const FHhAxialCoord& Cell)
		{
			return MakeTuple(FMath::Abs(Cell.CellCoord.Y - Row), Step * Cell.CellCoord.X);
		};
		const int32 NumCells = UHhGridFunctions::GetHexSpiralLength(Model.GetGridRadius());
		for (int32 N = 0; N < NumCells; ++N)
		{
			const FHhAxialCoord Cell = UHhGridFunctions::MakeHexAxialCoordFromSpiral(N);
			if (Model.IsLocationInBounds(Cell) && (!Best.IsSet() || GetRank(Cell) < GetRank(*Best)))
			{
				Best = Cell;
			}
		}
		return Best.Get(FHhAxialCoord(0, 0));
	}

	FVector2D CellPoint(const FHhAxialCoord& Location)
	{
		return UHhGridFunctions::HexAxialCoordToPoint(Location, 1.f);
	}
}

void UInventoryUISubsystem::SetNavigableContainers(const TArray<UObject*>& Containers)
{
	UObject* Current = GetCursorContainer();
	if (Current)
	{
		RememberedCursorLocations.Add(Current, CursorLocation);
	}

	NavigableContainers.Reset();
	for (UObject* Container : Containers)
	{
		if (IsValid(Container) && Cast<IItemsContainer_Model>(Container))
		{
			NavigableContainers.AddUnique(Container);
		}
	}

	const int32 CurrentIndex = Current ? NavigableContainers.IndexOfByKey(Current) : INDEX_NONE;
	if (CurrentIndex != INDEX_NONE)
	{
		CursorContainerIndex = CurrentIndex;
	}
	else if (NavigableContainers.Num() > 0)
	{
		EnterContainer(0);
	}
	else
	{
		CursorContainerIndex = INDEX_NONE;
		bCursorActive = false;
	}
	NotifyChanged();
}

void UInventoryUISubsystem::EnterContainer(const int32 Index)
{
	CursorContainerIndex = Index;
	const FHhAxialCoord* Remembered = RememberedCursorLocations.Find(GetCursorContainer());
	CursorLocation = Remembered && InventoryUISubsystemPrivate::IsInBounds(GetCursorModel(), *Remembered) ? *Remembered : FHhAxialCoord(0, 0);
	CursorAnchorX = GetCellScreenX(CursorLocation);
}

UObject* UInventoryUISubsystem::GetCursorContainer() const
{
	return NavigableContainers.IsValidIndex(CursorContainerIndex) ? NavigableContainers[CursorContainerIndex].Get() : nullptr;
}

IItemsContainer_Model* UInventoryUISubsystem::GetCursorModel() const
{
	return Cast<IItemsContainer_Model>(GetCursorContainer());
}

double UInventoryUISubsystem::GetCellScreenX(const FHhAxialCoord& Location)
{
	return InventoryUISubsystemPrivate::CellPoint(Location).X;
}

void UInventoryUISubsystem::SetCursorActive(const bool bActive)
{
	if (bCursorActive != bActive)
	{
		bCursorActive = bActive;
		NotifyChanged();
	}
}

bool UInventoryUISubsystem::MoveCursor(const FVector2D& Direction)
{
	using namespace InventoryUISubsystemPrivate;

	const IItemsContainer_Model* Model = GetCursorModel();
	if (!Model || Direction.IsNearlyZero())
	{
		return false;
	}

	// Input y points up, grid (screen) y points down.
	const FVector2D Wanted = FVector2D(Direction.X, -Direction.Y).GetSafeNormal();

	TOptional<FHhAxialCoord> Best;
	FHhAxialCoord BestOffset;
	double BestScore = -1.0;
	double BestAnchorDistance = 0.0;
	double BestX = 0.0;
	for (const FHhAxialCoord& Offset : InventoryLayout::GetNeighborOffsets())
	{
		const FHhAxialCoord Candidate = InventoryLayout::Offset(CursorLocation, Offset);
		if (!IsInBounds(Model, Candidate))
		{
			continue;
		}

		const double Score = CellPoint(Offset).GetSafeNormal() | Wanted;
		if (Score < UInventoryUISettings::Get().MinDirectionCos)
		{
			continue;
		}

		// Equally good directions (straight up / down): keep the column, then prefer the right-hand cell.
		const double X = CellPoint(Candidate).X;
		const double AnchorDistance = FMath::Abs(X - CursorAnchorX);
		const bool bBetter = !Best.IsSet()
			|| Score > BestScore + UInventoryUISettings::Get().DirectionTolerance
			|| (Score > BestScore - UInventoryUISettings::Get().DirectionTolerance
				&& (AnchorDistance < BestAnchorDistance - UInventoryUISettings::Get().DirectionTolerance
					|| (AnchorDistance < BestAnchorDistance + UInventoryUISettings::Get().DirectionTolerance && X > BestX)));
		if (bBetter)
		{
			Best = Candidate;
			BestOffset = Offset;
			BestScore = Score;
			BestAnchorDistance = AnchorDistance;
			BestX = X;
		}
	}

	if (!Best.IsSet())
	{
		const bool bHorizontal = FMath::Abs(Wanted.X) > FMath::Abs(Wanted.Y);
		if (bHorizontal && CrossIntoNeighbor(Wanted.X > 0.0 ? 1 : -1))
		{
			return true;
		}
		SetCursorActive(true);
		return false;
	}

	CursorLocation = Best.GetValue();
	if (BestOffset.CellCoord.Y == 0)
	{
		// Horizontal moves pick a new column.
		CursorAnchorX = GetCellScreenX(CursorLocation);
	}
	bCursorActive = true;
	NotifyChanged();
	return true;
}

bool UInventoryUISubsystem::CrossIntoNeighbor(const int32 Step)
{
	const int32 Target = CursorContainerIndex + Step;
	const IItemsContainer_Model* Model = NavigableContainers.IsValidIndex(Target) ? Cast<IItemsContainer_Model>(NavigableContainers[Target].Get()) : nullptr;
	if (!Model)
	{
		return false;
	}

	RememberedCursorLocations.Add(GetCursorContainer(), CursorLocation);
	CursorContainerIndex = Target;
	CursorLocation = InventoryUISubsystemPrivate::FindEntryCell(*Model, CursorLocation.CellCoord.Y, Step);
	CursorAnchorX = GetCellScreenX(CursorLocation);
	bCursorActive = true;
	NotifyChanged();
	return true;
}

void UInventoryUISubsystem::SwitchCursorContainer(const int32 Step)
{
	const int32 Num = NavigableContainers.Num();
	if (Num == 0 || Step == 0)
	{
		return;
	}

	if (UObject* Current = GetCursorContainer())
	{
		RememberedCursorLocations.Add(Current, CursorLocation);
	}
	const int32 From = FMath::Max(CursorContainerIndex, 0);
	EnterContainer(((From + FMath::Sign(Step)) % Num + Num) % Num);
	bCursorActive = true;
	NotifyChanged();
}

UInventoryItem* UInventoryUISubsystem::GetItemAtCursor() const
{
	const IItemsContainer_Model* Model = GetCursorModel();
	return Model ? InventoryUISubsystemPrivate::FindItemAt(*Model, CursorLocation) : nullptr;
}

void UInventoryUISubsystem::ConfirmAtCursor()
{
	if (UObject* CursorContainer = GetCursorContainer())
	{
		bCursorActive = true;
		ConfirmAt(CursorContainer, CursorLocation);
	}
}

void UInventoryUISubsystem::ConfirmAtCell(UObject* Container, const FHhAxialCoord& Location)
{
	bCursorActive = false;
	ConfirmAt(Container, Location);
}

void UInventoryUISubsystem::ConfirmAt(UObject* Container, const FHhAxialCoord& Location)
{
	const IItemsContainer_Model* Model = Cast<IItemsContainer_Model>(Container);
	if (!InventoryUISubsystemPrivate::IsInBounds(Model, Location))
	{
		return;
	}

	UInventoryItem* Selected = SelectedItem.Get();
	UInventoryItem* AtCell = InventoryUISubsystemPrivate::FindItemAt(*Model, Location);
	if (!Selected || Selected == AtCell)
	{
		// Pick up the item in the cell, or put the selected one back down.
		SelectedItem = Selected ? nullptr : AtCell;
		NotifyChanged();
		return;
	}

	// Items are created with their inventory component as the outer, which is a container model.
	SelectedItem.Reset();
	if (IItemsContainer_Model* Source = Cast<IItemsContainer_Model>(Selected->GetOuter()))
	{
		Source->RequestTransferItem(Selected, TScriptInterface<IItemsContainer_Model>(Container), Location);
	}
	NotifyChanged();
}

bool UInventoryUISubsystem::QuickTransfer(UInventoryItem* Item)
{
	IItemsContainer_Model* Source = Item ? Cast<IItemsContainer_Model>(Item->GetOuter()) : nullptr;
	const UInventoryComponent* SourceInventory = Item ? UInventoryComponent::FindInventory(Item->GetOuter()) : nullptr;
	if (!Source || !SourceInventory)
	{
		return false;
	}

	bool bSourceListed = false;
	UInventoryComponent* Target = nullptr;
	for (const TWeakObjectPtr<UObject>& Container : NavigableContainers)
	{
		UInventoryComponent* Inventory = UInventoryComponent::FindInventory(Container.Get());
		bSourceListed |= Inventory == SourceInventory;
		Target = Inventory && Inventory != SourceInventory ? Inventory : Target;
	}
	const TArray<FHhAxialCoord> Locations = bSourceListed && Target ? InventoryStacks::Plan(*Target, *Item).Locations : TArray<FHhAxialCoord>();
	if (Locations.IsEmpty())
	{
		return false;
	}

	if (SelectedItem.Get() == Item)
	{
		SelectedItem.Reset();
	}
	for (const FHhAxialCoord& Location : Locations)
	{
		Source->RequestTransferItem(Item, TScriptInterface<IItemsContainer_Model>(Target), Location);
	}
	NotifyChanged();
	return true;
}

UInventoryItem* UInventoryUISubsystem::TickDestroyHold(const bool bHeld, const UInventoryComponent* OwnInventory, const float DeltaTime)
{
	UInventoryItem* Displayed = GetDisplayedItem();
	const bool bOwn = Displayed && OwnInventory && UInventoryComponent::FindInventory(Displayed->GetOuter()) == OwnInventory;
	const float OldProgress = DestroyHold.GetProgress();
	UInventoryItem* Completed = DestroyHold.Tick(bHeld, bOwn ? Displayed : nullptr, DeltaTime);
	if (DestroyHold.GetProgress() != OldProgress)
	{
		OnDestroyHoldChanged.Broadcast();
	}
	return Completed;
}

bool UInventoryUISubsystem::CancelSelection()
{
	if (!SelectedItem.IsValid())
	{
		return false;
	}
	SelectedItem.Reset();
	NotifyChanged();
	return true;
}
