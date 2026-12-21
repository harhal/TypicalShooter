#include "GameLoop/SurrenderComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "Input/GameInputDefinitions.h"
#include "TypicalShooter.h"
#include "UI/Slate/SurrenderDialog.h"

namespace SurrenderComponentPrivate
{
	/** Above the HUD and the inventory screen, below the run's end screen. */
	constexpr int32 ZOrder = 40;
}

USurrenderComponent::USurrenderComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

USurrenderComponent* USurrenderComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<USurrenderComponent>() : nullptr;
}

UPlayerLifeComponent* USurrenderComponent::FindOwnLife() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	return Controller ? UPlayerLifeComponent::Find(Controller->GetPawn()) : nullptr;
}

bool USurrenderComponent::CanSurrender() const
{
	const UPlayerLifeComponent* Life = FindOwnLife();
	return Life && Life->IsMortal() && !Life->IsDead();
}

void USurrenderComponent::ToggleDialog()
{
	if (bDialogOpen)
	{
		Cancel();
	}
	else
	{
		OpenDialog();
	}
}

void USurrenderComponent::OpenDialog()
{
	if (bDialogOpen || !CanSurrender())
	{
		return;
	}
	bDialogOpen = true;
	ShowDialog();
	SetDialogInput(true);
}

void USurrenderComponent::Confirm()
{
	if (!bDialogOpen)
	{
		return;
	}
	CloseDialog();
	UE_LOG(LogTypicalShooter, Log, TEXT("%s leaves the shift"), *GetNameSafe(GetOwner()));
	if (GetOwner()->HasAuthority())
	{
		Surrender();
	}
	else
	{
		ServerSurrender();
	}
}

void USurrenderComponent::Cancel()
{
	CloseDialog();
}

void USurrenderComponent::CloseDialog()
{
	if (!bDialogOpen)
	{
		return;
	}
	bDialogOpen = false;
	HideDialog();
	SetDialogInput(false);
}

void USurrenderComponent::ServerSurrender_Implementation()
{
	Surrender();
}

void USurrenderComponent::Surrender() const
{
	if (UPlayerLifeComponent* Life = FindOwnLife(); Life && Life->IsMortal())
	{
		Life->Die();
	}
}

void USurrenderComponent::ShowDialog()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!LocalPlayer || !Viewport)
	{
		return;
	}
	Dialog = SNew(SSurrenderDialog);
	Viewport->AddViewportWidgetForPlayer(LocalPlayer, Dialog.ToSharedRef(), SurrenderComponentPrivate::ZOrder);
}

void USurrenderComponent::HideDialog()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Dialog.IsValid() && LocalPlayer && Viewport)
	{
		Viewport->RemoveViewportWidgetForPlayer(LocalPlayer, Dialog.ToSharedRef());
	}
	Dialog.Reset();
}

void USurrenderComponent::SetDialogInput(const bool bEnabled)
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	UEnhancedInputLocalPlayerSubsystem* Input = Controller
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr;
	if (!Input)
	{
		return;
	}
	if (!DialogIMC)
	{
		DialogIMC = GameInput::LoadContext(EGameInputContext::Dialog);
	}
	if (DialogIMC && bEnabled)
	{
		Input->AddMappingContext(DialogIMC, DialogIMCPriority);
	}
	else if (DialogIMC)
	{
		Input->RemoveMappingContext(DialogIMC);
	}
}

void USurrenderComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseDialog();
	Super::EndPlay(EndPlayReason);
}
