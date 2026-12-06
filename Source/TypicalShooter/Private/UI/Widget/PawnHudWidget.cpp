#include "UI/Widget/PawnHudWidget.h"

#include "GameFramework/PlayerController.h"

void UPawnHudWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	if (APlayerController* Player = FollowedPlayer.Get())
	{
		Player->OnPossessedPawnChanged.RemoveDynamic(this, &UPawnHudWidget::HandlePossessedPawnChanged);
	}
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
}

UObject* UPawnHudWidget::FindModel(const APawn* Pawn, const TSubclassOf<UInterface> InterfaceClass)
{
	return Pawn ? Pawn->FindComponentByInterface(InterfaceClass) : nullptr;
}

void UPawnHudWidget::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	HandlePawnChanged(NewPawn);
}
