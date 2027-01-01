#include "GameLoop/PauseMenuComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameLoop/ComicScreenComponent.h"
#include "GameLoop/LobbyStationScreenComponent.h"
#include "GameLoop/SurrenderComponent.h"
#include "PlayerOptions/PlayerOptions.h"
#include "GameLoop/ModalScreenInput.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TypicalShooter.h"
#include "TypicalShooterPlayerController.h"
#include "UI/Slate/PauseMenuPanel.h"
#include "GameLoop/GameLoopSettings.h"

namespace PauseMenuComponentPrivate
{
	/** Above the HUD and the inventory screen, below the run's end screen and the key bindings screen. */
}

UPauseMenuComponent::UPauseMenuComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

UPauseMenuComponent* UPauseMenuComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<UPauseMenuComponent>() : nullptr;
}

bool UPauseMenuComponent::CanClockOut() const
{
	const USurrenderComponent* Surrender = USurrenderComponent::Find(GetOwner());
	return Surrender && Surrender->CanSurrender();
}

void UPauseMenuComponent::Toggle()
{
	if (bOpen)
	{
		Close();
	}
	else
	{
		Open();
	}
}

void UPauseMenuComponent::Open()
{
	if (bOpen)
	{
		return;
	}
	if (ULobbyStationScreenComponent* Station = ULobbyStationScreenComponent::Find(GetOwner()))
	{
		Station->Close();
	}
	if (UComicScreenComponent* Comic = UComicScreenComponent::Find(GetOwner()))
	{
		Comic->SetCovered(true);
	}
	bOpen = true;
	State = FPauseMenuState::Make(CanClockOut());
	ShowWidget();
	SetMenuInput(true);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: opened the pause menu"), *GetNameSafe(GetOwner()));
}

void UPauseMenuComponent::Close()
{
	if (!bOpen)
	{
		return;
	}
	bOpen = false;
	HideWidget();
	SetMenuInput(false);
	if (UComicScreenComponent* Comic = UComicScreenComponent::Find(GetOwner()))
	{
		Comic->SetCovered(false);
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: closed the pause menu"), *GetNameSafe(GetOwner()));
}

void UPauseMenuComponent::Navigate(const int32 Direction)
{
	if (bOpen)
	{
		State.Step(Direction);
		Refresh();
	}
}

void UPauseMenuComponent::Confirm()
{
	if (bOpen)
	{
		Run(State.Confirm());
	}
}

void UPauseMenuComponent::Cancel()
{
	if (bOpen)
	{
		Run(State.Cancel());
	}
}

void UPauseMenuComponent::HoverItem(const EPauseMenuItem Item)
{
	if (bOpen)
	{
		State.Select(Item);
		Refresh();
	}
}

void UPauseMenuComponent::ActivateItem(const EPauseMenuItem Item)
{
	if (bOpen && State.Page == EPauseMenuPage::Items && State.Items.Contains(Item))
	{
		State.Select(Item);
		Confirm();
	}
}

void UPauseMenuComponent::Run(const EPauseMenuAction Action)
{
	switch (Action)
	{
	case EPauseMenuAction::None:
		Refresh();
		break;
	case EPauseMenuAction::Close:
		Close();
		break;
	case EPauseMenuAction::OpenKeyBindings:
		Close();
		if (ATypicalShooterPlayerController* Controller = Cast<ATypicalShooterPlayerController>(GetOwner()))
		{
			Controller->OpenKeyBindings();
		}
		break;
	case EPauseMenuAction::SwitchEnemyBars:
		UPlayerOptions::Get().SetShowsEnemyBars(!UPlayerOptions::Get().ShowsEnemyBars());
		Refresh();
		break;
	case EPauseMenuAction::ClockOut:
		Close();
		if (USurrenderComponent* Surrender = USurrenderComponent::Find(GetOwner()))
		{
			Surrender->ClockOut();
		}
		break;
	case EPauseMenuAction::Quit:
		Close();
		if (QuitOverride)
		{
			QuitOverride();
		}
		else
		{
			// Ends PIE in the editor, the game otherwise.
			UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(GetOwner()), EQuitPreference::Quit, false);
		}
		break;
	}
}

void UPauseMenuComponent::Refresh()
{
	if (Widget.IsValid())
	{
		Widget->SetState(State);
	}
}

void UPauseMenuComponent::ShowWidget()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!LocalPlayer || !Viewport)
	{
		return;
	}
	const TWeakObjectPtr<UPauseMenuComponent> WeakThis = this;
	Widget = SNew(SPauseMenu)
		.OnHovered_Lambda([WeakThis](const EPauseMenuItem Item)
		{
			if (WeakThis.IsValid())
			{
				WeakThis->HoverItem(Item);
			}
		})
		.OnClicked_Lambda([WeakThis](const EPauseMenuItem Item)
		{
			if (WeakThis.IsValid())
			{
				WeakThis->ActivateItem(Item);
			}
		});
	Widget->SetState(State);
	Viewport->AddViewportWidgetForPlayer(LocalPlayer, Widget.ToSharedRef(), GetDefault<UGameLoopSettings>()->DialogLayer);
}

void UPauseMenuComponent::HideWidget()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Widget.IsValid() && LocalPlayer && Viewport)
	{
		Viewport->RemoveViewportWidgetForPlayer(LocalPlayer, Widget.ToSharedRef());
	}
	Widget.Reset();
}

void UPauseMenuComponent::SetMenuInput(const bool bEnabled)
{
	ModalScreenInput::Set(Cast<APlayerController>(GetOwner()), DialogIMC, GetDefault<UGameLoopSettings>()->DialogContextPriority, bEnabled);
}

void UPauseMenuComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}
