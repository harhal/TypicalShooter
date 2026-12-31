// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HhAxialCoord.h"
#include "TypicalShooterPlayerController.generated.h"

class AItemsContainer;
class UInventoryComponent;
class UInventoryItem;

class UInputAction;
class UInputMappingContext;
class UInventoryUISubsystem;
class ULevelPowerLinksComponent;
class URunSpectatorComponent;
class URunOutcomeNoticeComponent;
class USurrenderComponent;
class UPauseMenuComponent;
class ULobbyStationScreenComponent;
class UComicScreenComponent;
class SKeyBindingsPanel;
class SWidget;

/** The container opened on the inventory screen changed (nullptr = closed). */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnOpenedItemsContainerChanged, AItemsContainer*);
/** The inventory screen opened (true) or closed (false). */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventoryOpenedChanged, bool);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnScreenOpenChanged, bool);
struct FInputActionValue;

UCLASS(abstract, config="Game")
class TYPICALSHOOTER_API ATypicalShooterPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	ATypicalShooterPlayerController();

protected:

	UPROPERTY(EditAnywhere, Category="Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultIMCs;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> PrimaryInteractAction;

	/** Opens / closes the player's inventory screen. */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> ToggleInventoryAction;

	virtual void BeginPlay() override;

	virtual void SetupInputComponent() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	
	virtual void PlayerTick(float DeltaTime) override;

	/**
	 * Interacts with the selected interaction candidate. For a container this opens the inventory
	 * together with the container; while a container is open does nothing (E / X move items then).
	 */
	UFUNCTION(BlueprintNativeEvent)
	void PrimaryInteract();

	void ToggleInventory();

public:
	/** Shows the inventory screen: mouse cursor on, game + UI input. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void OpenInventory();

	/** Hides the inventory screen (and the opened container): back to game-only input. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void CloseInventory();

	UFUNCTION(BlueprintPure, Category="Inventory")
	bool IsInventoryOpened() const { return bInventoryOpened; }

	/** Key bindings screen (Docs/Features/InventoryUI.md, R-I2): F1 toggles it; game + UI input while open. */
	UFUNCTION(BlueprintCallable, Category="Input")
	void ToggleKeyBindings();
	/** Esc / Menu and the dialog context's up / down, confirm, cancel -> the pause menu (GameLoop R17), cancel also
	 *  closes a lobby station screen. */
	void BindDialogInput(class UEnhancedInputComponent& Input);
	void HandleDialogNavigate(const FInputActionValue& Value);

	/** Re-applies the input mode after a screen (pause menu) opened or closed. */
	void RefreshInputMode();

	UFUNCTION(BlueprintCallable, Category="Input")
	void OpenKeyBindings();

	UFUNCTION(BlueprintCallable, Category="Input")
	void CloseKeyBindings();

	UFUNCTION(BlueprintPure, Category="Input")
	bool IsKeyBindingsOpened() const { return KeyBindingsPanel.IsValid(); }

	/** The key bindings panel while the screen is open. */
	TSharedPtr<SKeyBindingsPanel> GetKeyBindingsPanel() const { return KeyBindingsPanel; }

	/** A screen covers the game (inventory, lobby station, pause menu): the combat HUD, crosshair, interaction list and
	 *  target outline hide (GameLoop R4, R17). */
	bool IsScreenOpen() const;

	/** IsScreenOpen changed; local player only. */
	FOnScreenOpenChanged& GetScreenOpenChangedDelegate() { return ScreenOpenChanged; }

	/** A screen opened / closed: input mode and the screen delegate (the screens' components call it). */
	void RefreshScreens();

	/** A screen (inventory, key bindings, pause menu, lobby station) has the input: gameplay keys such as attacks are
	 *  ignored. */
	bool IsGameInputBlocked() const;

	/** Player's machine: what they find in Container came from the server (LootGeneration R16). */
	void HandleContainerContentsArrived(const AItemsContainer& Container);

	/** Closes only the container part of the inventory screen. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void CloseItemsContainer();

	UFUNCTION(BlueprintPure, Category="Inventory")
	AItemsContainer* GetOpenedItemsContainer() const { return OpenedContainer.Get(); }

	/** Local player only, null = closed: grids with bShowOpenedContainer follow it (any AItemsContainer
	 *  class, e.g. shop offers, LevelStructures D1). */
	FOnOpenedItemsContainerChanged& GetOpenedItemsContainerChangedDelegate() { return OpenedItemsContainerChanged; }

	/** Local player only. The inventory screen shows itself by it, the combat HUD hides. */
	FOnInventoryOpenedChanged& GetInventoryOpenedChangedDelegate() { return InventoryOpenedChanged; }

	/**
	 * Asks the server to put Item (placed in Source) at Location of Target (may equal Source; an occupied cell swaps).
	 * Both inventories must be accessible to this player (InventoryAccess::IsAllowed).
	 */
	void RequestTransferItem(UInventoryComponent* Source, UInventoryItem* Item, UInventoryComponent* Target, const FHhAxialCoord& Location);

	/** Asks the server to rotate Item (placed in Inventory) by Steps clockwise 60-degree steps; Inventory must be accessible. */
	void RequestRotateItem(UInventoryComponent* Inventory, UInventoryItem* Item, int32 Steps = 1);

	/** Asks the server to destroy Item; only items of the controlled pawn's own inventory. */
	void RequestDestroyItem(UInventoryItem* Item);

	/** Rotates the displayed item (UInventoryUISubsystem::GetDisplayedItem) a step clockwise. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void RotateFocusedItem();

	/** Moves the item selected in the inventory UI from the opened container to the first free cell of the pawn's inventory. */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void TakeSelectedItem();

	/**
	 * E / X on the inventory screen: the displayed item goes from the opened container to the pawn's inventory or back.
	 * Without an opened container interacts with the selected target, as outside the screen.
	 */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void QuickTransferDisplayedItem();

	/** Moves every item of the opened container into the pawn's inventory (as many as fit). */
	UFUNCTION(BlueprintCallable, Category="Inventory")
	void TakeAllFromOpenedContainer();

protected:
	UFUNCTION(Server, Reliable)
	void ServerTransferItem(UInventoryComponent* Source, UInventoryItem* Item, UInventoryComponent* Target, FHhAxialCoord Location);

	UFUNCTION(Server, Reliable)
	void ServerRotateItem(UInventoryComponent* Inventory, UInventoryItem* Item, int32 Steps);

	UFUNCTION(Server, Reliable)
	void ServerDestroyItem(UInventoryItem* Item);

	/** Items == empty takes everything Source holds. */
	UFUNCTION(Server, Reliable)
	void ServerTakeItems(UInventoryComponent* Source, const TArray<UInventoryItem*>& Items);

	/** The player opened Container: the server rolls what they find in it, the first time. */
	UFUNCTION(Server, Reliable)
	void ServerOpenContainer(AItemsContainer* Container);

	/** Client: interacts with Target on the server (exits and puzzle buttons act only there), if it is in interaction range. */
	UFUNCTION(Server, Reliable)
	void ServerInteract(AActor* Target);

	/** Priority of InventoryIMC over the gameplay contexts (its actions consume their keys: A does not jump, the stick does not walk). */
	UPROPERTY(EditDefaultsOnly, Category="Input")
	int32 InventoryIMCPriority = 1;

	/** How far a stick has to be pushed to move the inventory cursor, 0..1. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (ClampMin = 0, ClampMax = 1))
	float NavigationThreshold = 0.f;

	/** A held direction repeats after this time... */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (ClampMin = 0, Units = "s"))
	float NavigationFirstRepeatDelay = 0.f;

	/** ... and then this often. */
	UPROPERTY(EditDefaultsOnly, Category = "Input", meta = (ClampMin = 0, Units = "s"))
	float NavigationRepeatInterval = 0.f;

private:
	UInventoryComponent* GetPawnInventory() const;
	/** What this player finds in the opened container; null while it is on its way from the server. */
	UInventoryComponent* GetOpenedContainerInventory() const;
	UInventoryUISubsystem* GetInventoryUI() const;

	/** Asks the server to move Item from the opened container to the pawn's inventory. */
	void TakeItem(UInventoryItem* Item);

	/** Tells the UI cursor which grids are on screen: the pawn's inventory, then the opened container. */
	void UpdateNavigableContainers();

	// Gamepad / keyboard inventory controls: generated assets (GameInput table), loaded by CreateInventoryInput.
	void CreateInventoryInput();
	void HandleInventoryNavigate(const FInputActionValue& Value);
	void HandleInventoryNavigateReleased();
	void HandleInventoryConfirm();
	void HandleInventoryCancel();
	void HandleInventorySwitchGrid(const FInputActionValue& Value);

	/** Steps the interaction target selection (positive = down the list); ignored while the inventory is open. */
	void HandleInteractionSelect(const FInputActionValue& Value);

	/**
	 * Always active: gamepad bindings for opening the inventory / interacting (IMC_Default has keyboard ones) and
	 * choosing the interaction target (D-pad up / down, mouse wheel).
	 */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> GamepadIMC;

	/** Active while the inventory is open: cursor navigation, confirm / cancel, grid switching, take / take all, rotate. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InventoryIMC;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryNavigateAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryConfirmAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryCancelAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventorySwitchGridAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryTakeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryTakeAllAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryRotateAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InventoryDestroyAction;

	/** The destroy key is down (InventoryUI R-S11); PlayerTick counts the hold. */
	bool bDestroyHeld = false;
	void HandleInventoryDestroy(const FInputActionValue& Value);
	void UpdateDestroyHold(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractionSelectAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> KeyBindingsAction;

	FOnOpenedItemsContainerChanged OpenedItemsContainerChanged;
	FOnInventoryOpenedChanged InventoryOpenedChanged;

	/** The key bindings screen while open: the panel and the centred box added to the viewport. */
	TSharedPtr<SKeyBindingsPanel> KeyBindingsPanel;
	TSharedPtr<SWidget> KeyBindingsOverlay;

	/** Held stick / D-pad direction: one step on press, then auto-repeat. */
	bool bNavigationHeld = false;
	/** Held direction rounded to one of eight. */
	FIntPoint NavigationSector = FIntPoint::ZeroValue;
	double NextNavigationRepeatTime = 0.0;

	/** The interaction candidate selected in the pawn's UInteractionComponent (Docs/Features/Interaction.md, R4). */
	AActor* FindInteractionTarget() const;

	/** Plays the interaction animation (Action.Interact) on the pawn, locally first (locomotion R8b). */
	void PlayInteractAction() const;
	bool IsInInteractionRange(const AActor* Actor) const;

	/** Game-only input with hidden cursor, or game + UI input with visible cursor. */
	void ApplyInputMode(bool bUIVisible);

	/**
	 * Outlines the selected interaction target, none while the inventory is open (Docs/Features/Interaction.md, R8).
	 * Runs here, not in the HUD list: a collapsed widget stops ticking and would leave the last outline on.
	 */
	void UpdateInteractionHighlight();

	TWeakObjectPtr<AActor> HighlightedTarget;

	/** Lasers from the selected mechanism to what it powers (Docs/Features/TileStates.md, R36). */
	UPROPERTY(VisibleAnywhere, Category="Interaction")
	TObjectPtr<ULevelPowerLinksComponent> PowerLinks;

	/** Watching the players still alive after the own pawn died in a run (GameLoop R13). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<URunSpectatorComponent> Spectator;

	/** The run's end screen (GameLoop R14, R15). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<URunOutcomeNoticeComponent> OutcomeNotice;

	/** Leaving the shift (GameLoop R16). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USurrenderComponent> Surrender;

	/** Esc / Menu (GameLoop R17). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPauseMenuComponent> PauseMenu;

	/** The lobby station screen (GameLoop R3, R4). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<ULobbyStationScreenComponent> StationScreen;

	/** The comics of the story (ChapterEnding R9). */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UComicScreenComponent> ComicScreen;

	TWeakObjectPtr<AItemsContainer> OpenedContainer;
	bool bContainerOpened = false;
	bool bInventoryOpened = false;
	void UpdateScreenOpen();
	/** IsScreenOpen as last broadcast. */
	bool bScreenOpen = false;
	FOnScreenOpenChanged ScreenOpenChanged;
};
