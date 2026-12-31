// The inventory screen (InventoryUI R-S1): the player's grid in the middle, around it the displayed item, the character's
// picture, the opened container, the stats, Take All and the Destroy zone. BP_HUD only holds it: it shows and hides
// itself by the controller's inventory delegate and follows the owning player's pawn.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"
#include "UI/Widget/PawnHudWidget.h"
#include "InventoryScreenWidget.generated.h"

class AItemsContainer;
class ATypicalShooterPlayerController;
class SCharacterStatsPanel;
class SInventoryAreaButtons;
class SInventoryKeyHintsLine;
class SInventoryScreen;
class UCharacterPreviewComponent;
class UCharacterStats_Presenter;
class UEnhancedInputUserSettings;
class UInventoryGridWidget;
class UInventoryItem;
class UInventoryItemInfoWidget;

UCLASS()
class TYPICALSHOOTER_API UInventoryScreenWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	UInventoryScreenWidget();

	/** Rings shown before the pawn's inventory tells its own number. */
	UPROPERTY(EditAnywhere, Category = "InventoryScreen")
	int32 PreviewGridRadius = 1;

	const UInventoryGridWidget* GetPlayerGrid() const { return PlayerGrid; }
	const UInventoryItemInfoWidget* GetItemInfo() const { return ItemInfo; }
	const UInventoryGridWidget* GetContainerGrid() const { return ContainerGrid; }
	bool IsContainerShown() const { return GetOpenedContainer() != nullptr; }
	/** Picture of the character; exists only while the screen is open. */
	const UCharacterPreviewComponent* GetPreview() const { return Preview.Get(); }
	TSharedPtr<SInventoryScreen> GetSlateScreen() const { return Screen; }
	TSharedPtr<SCharacterStatsPanel> GetStatsPanel() const { return StatsPanel; }
	TSharedPtr<SInventoryKeyHintsLine> GetKeyHints() const { return KeyHints; }
	/** Null in Shipping builds. */
	TSharedPtr<SInventoryAreaButtons> GetAreaButtons() const { return AreaButtons; }

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;
	virtual void HandleInventoryOpened(bool bOpened) override;
	/** The screen shows by the inventory alone, not hidden by it like the combat HUD. */
	virtual void HandleScreenOpen(bool bOpen) override {}

private:
	void MakeParts();
	/** The player's grid with the debug buttons of its closed areas (ItemUpgrades R28a). */
	TSharedRef<SWidget> MakeGridPart();
	TSharedRef<SWidget> MakeContainerPart();
	TSharedRef<SWidget> MakeTakeAllPart();
	TSharedRef<SWidget> MakeCharacterPart();
	void OpenPreview();
	void ClosePreview();

	/** The key hints follow the last used device, the opened container and the player's bindings while the screen is open. */
	void FollowKeys();
	void StopFollowingKeys();
	void RefreshKeyHints();
	UEnhancedInputUserSettings* GetInputSettings() const;
	UFUNCTION()
	void HandleBindingsChanged(UEnhancedInputUserSettings* Settings);

	ATypicalShooterPlayerController* GetShooterController() const;
	AItemsContainer* GetOpenedContainer() const;
	int32 GetShownGridRadius() const;
	FText GetContainerName() const;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryGridWidget> PlayerGrid;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryGridWidget> ContainerGrid;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryItemInfoWidget> ItemInfo;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterStats_Presenter> StatsPresenter;

	TWeakObjectPtr<UCharacterPreviewComponent> Preview;

	/** Properties, so the textures stay referenced while Slate draws them. */
	UPROPERTY(Transient)
	FSlateBrush PreviewBrush;

	UPROPERTY(Transient)
	FSlateBrush PreviewFrame;

	UPROPERTY(Transient)
	FButtonStyle ButtonStyle;

	TSharedPtr<SInventoryScreen> Screen;
	TSharedPtr<SCharacterStatsPanel> StatsPanel;
	TSharedPtr<SInventoryKeyHintsLine> KeyHints;
	TSharedPtr<SInventoryAreaButtons> AreaButtons;
	FDelegateHandle DeviceChangedHandle;
	FDelegateHandle ContainerChangedHandle;
};
