#include "UI/Widget/PawnHudWidget.h"

#include "GameFramework/PlayerController.h"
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
		}
	}
	InventoryOpenedHandle.Reset();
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
	}
}

void UPawnHudWidget::HandleInventoryOpened(const bool bOpened)
{
	if (bOpened && !VisibilityBeforeInventory)
	{
		VisibilityBeforeInventory = GetVisibility();
		SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (!bOpened && VisibilityBeforeInventory)
	{
		SetVisibility(*VisibilityBeforeInventory);
		VisibilityBeforeInventory.Reset();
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
