// Base of the combat HUD widgets (MVP): follows the owning player's pawn and hands it to the subclass, which points its
// presenter at the model found on the pawn (FindModel). Hidden while a screen covers the game (inventory, InventoryUI R-S5;
// lobby station, pause menu, GameLoop R4 / R17) and in the lobby (GameLoop R2). No owning player (e.g. a widget made in a test) = no pawn.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "GameFramework/Pawn.h"
#include "PawnHudWidget.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UPawnHudWidget : public UWidget
{
	GENERATED_BODY()

public:
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	/** Call from RebuildWidget once the presenter has its view: reports the current pawn and every later one. */
	void FollowOwningPawn();

	/** The owning player's pawn changed (null = none). */
	virtual void HandlePawnChanged(APawn* Pawn) {}

	/** The inventory screen of the owning player opened / closed; also called once when the player is found. */
	virtual void HandleInventoryOpened(bool bOpened) {}

	/** A screen (ATypicalShooterPlayerController::IsScreenOpen) opened / closed; also called once when the player is
	 *  found. Collapses the widget meanwhile, and always in the lobby (GameLoopRules::ShowsCombatHud). */
	virtual void HandleScreenOpen(bool bOpen);

	/** First component of Pawn implementing the model interface InterfaceClass, or null. */
	static UObject* FindModel(const APawn* Pawn, TSubclassOf<UInterface> InterfaceClass);

private:
	UFUNCTION()
	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	TWeakObjectPtr<APlayerController> FollowedPlayer;
	FDelegateHandle InventoryOpenedHandle;
	FDelegateHandle ScreenOpenHandle;
	/** Visibility to come back to after the screen closes; set while one is open. */
	TOptional<ESlateVisibility> VisibilityBeforeScreen;
};
