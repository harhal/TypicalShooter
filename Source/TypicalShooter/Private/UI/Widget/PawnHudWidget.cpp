#include "UI/Widget/PawnHudWidget.h"

#include "GameFramework/PlayerController.h"
#include "GameLoop/GameLoopRules.h"
#include "TypicalShooterPlayerController.h"

void UPawnHudWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (APlayerController* Player = FollowedPlayer.Get())
	{
		Player->OnPossessedPawnChanged.RemoveDynamic(this, &UPawnHudWidget::HandlePossessedPawnChanged);
		if (ATypicalShooterPlayerController* ShooterPlayer = Cast<ATypicalShooterPlayerController>(Player))
		{
			ShooterPlayer->GetInventoryOpenedChangedDelegate().Remove(InventoryOpenedHandle);
			ShooterPlayer->GetScreenOpenChangedDelegate().Remove(ScreenOpenHandle);
		}
	}
	InventoryOpenedHandle.Reset();
	ScreenOpenHandle.Reset();
	FollowedPlayer.Reset();
}

void UPawnHudWidget::FollowOwningPawn()
{
	APlayerController* Player = GetOwningPlayer();
	if (Player)
	{
		Player->OnPossessedPawnChanged.AddUniqueDynamic(this, &UPawnHudWidget::HandlePossessedPawnChanged);
	}
	FollowedPlayer = Player;
	HandlePawnChanged(Player ? Player->GetPawn() : nullptr);
	if (ATypicalShooterPlayerController* ShooterPlayer = Cast<ATypicalShooterPlayerController>(Player); ShooterPlayer && !InventoryOpenedHandle.IsValid())
	{
		InventoryOpenedHandle = ShooterPlayer->GetInventoryOpenedChangedDelegate().AddUObject(this, &UPawnHudWidget::HandleInventoryOpened);
		HandleInventoryOpened(ShooterPlayer->IsInventoryOpened());
		ScreenOpenHandle = ShooterPlayer->GetScreenOpenChangedDelegate().AddUObject(this, &UPawnHudWidget::HandleScreenOpen);
		HandleScreenOpen(ShooterPlayer->IsScreenOpen());
	}
}

void UPawnHudWidget::HandleScreenOpen(const bool bScreenOpen)
{
	// The lobby has no combat HUD at all (GameLoop R2).
	const bool bOpen = bScreenOpen || !GameLoopRules::ShowsCombatHud(GetWorld());
	if (bOpen && !VisibilityBeforeScreen)
	{
		VisibilityBeforeScreen = GetVisibility();
		SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (!bOpen && VisibilityBeforeScreen)
	{
		SetVisibility(*VisibilityBeforeScreen);
		VisibilityBeforeScreen.Reset();
	}
}

UObject* UPawnHudWidget::FindModel(const APawn* Pawn, const TSubclassOf<UInterface> InterfaceClass)
{
	return Pawn ? Pawn->FindComponentByInterface(InterfaceClass) : nullptr;
}

void UPawnHudWidget::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	HandlePawnChanged(NewPawn);
}
