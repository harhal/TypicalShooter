#include "GameLoop/RunOutcomeNoticeComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "UI/Slate/RunEndScreen.h"

namespace RunOutcomeNoticePrivate
{
	/** Above the HUD and the inventory screen. */
	constexpr int32 ZOrder = 50;
}

URunOutcomeNoticeComponent::URunOutcomeNoticeComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

URunOutcomeNoticeComponent* URunOutcomeNoticeComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<URunOutcomeNoticeComponent>() : nullptr;
}

void URunOutcomeNoticeComponent::NotifyOutcome(const ERunOutcome InOutcome)
{
	ClientShowOutcome(InOutcome);
}

void URunOutcomeNoticeComponent::ClientShowOutcome_Implementation(const ERunOutcome InOutcome)
{
	Outcome = InOutcome;
	ShowScreen();
}

void URunOutcomeNoticeComponent::ShowScreen()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!LocalPlayer || !Viewport || Outcome == ERunOutcome::None)
	{
		return;
	}
	HideScreen();
	Screen = SNew(SRunEndScreen).Outcome(Outcome);
	Viewport->AddViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef(), RunOutcomeNoticePrivate::ZOrder);
}

void URunOutcomeNoticeComponent::HideScreen()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Screen.IsValid() && LocalPlayer && Viewport)
	{
		Viewport->RemoveViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef());
	}
	Screen.Reset();
}

void URunOutcomeNoticeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideScreen();
	Super::EndPlay(EndPlayReason);
}
