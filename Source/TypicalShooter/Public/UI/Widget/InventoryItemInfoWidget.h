// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "InventoryItemInfoWidget.generated.h"

class FItemGridFeed;
class SInventoryItemInfo;
class UInventoryItem;
class UInventoryItem_Presenter;
class UItemCarrySubsystem;

/**
 * UMG wrapper around SInventoryItemInfo. By default follows UInventoryUISubsystem: shows the hovered item,
 * otherwise the selected one, otherwise nothing.
 */
UCLASS()
class TYPICALSHOOTER_API UInventoryItemInfoWidget : public UWidget
{
	GENERATED_BODY()

public:
	UInventoryItemInfoWidget();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ItemInfo")
	float IconSize = 0.f;

	/** Fixed panel width: a long description wraps into lines instead of widening (and clipping) the panel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ItemInfo")
	float InfoWidth = 0.f;

	/** Show what the owning player hovers / selects in inventory grids. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="ItemInfo")
	bool bFollowInventorySelection = true;

	/** Little room: the most important only (SInventoryItemInfo). Set before the widget is built. */
	TAttribute<bool> Compact = false;

	/** Shows Item explicitly (nullptr clears). */
	UFUNCTION(BlueprintCallable, Category="ItemInfo")
	void SetItem(UInventoryItem* Item);

	UFUNCTION(BlueprintPure, Category="ItemInfo")
	UInventoryItem* GetItem() const { return ShownItem.Get(); }

	TSharedPtr<const SInventoryItemInfo> GetSlateInfo() const { return SlateInfo; }

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	void HandleSelectionChanged();
	void ShowBuildInfo();
	UItemCarrySubsystem* GetCarry() const;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryItem_Presenter> Presenter;

	TWeakObjectPtr<UInventoryItem> ShownItem;
	/** Of the item's inventory. */
	TSharedPtr<FItemGridFeed> Builds;
	TSharedPtr<SInventoryItemInfo> SlateInfo;
	FDelegateHandle SelectionChangedHandle;
};
