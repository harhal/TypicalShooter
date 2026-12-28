#include "GameLoop/ComicScreenComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/ModalScreenInput.h"
#include "GameLoop/PauseMenuComponent.h"
#include "Input/GameInputDefinitions.h"
#include "Story/StoryComic.h"
#include "Story/StorySettings.h"
#include "TypicalShooter.h"
#include "Story/ComicScreen.h"

UComicScreenComponent::UComicScreenComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

UComicScreenComponent* UComicScreenComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<UComicScreenComponent>() : nullptr;
}

void UComicScreenComponent::Play(const UStoryComic& InComic, FSimpleDelegate OnFinished)
{
	Close();
	Comic = &InComic;
	Finished = MoveTemp(OnFinished);
	Reading = FComicReading();
	Reading.PageCount = InComic.Pages.Num();
	Screen = SNew(SComicScreen).PageSize(GetDefault<UStorySettings>()->PageSize);
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr; LocalPlayer && Viewport)
	{
		Viewport->AddViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef(), GetDefault<UStorySettings>()->ComicLayer);
	}
	const UPauseMenuComponent* PauseMenu = UPauseMenuComponent::Find(GetOwner());
	bCovered = PauseMenu && PauseMenu->IsOpen();
	if (!bCovered)
	{
		SetDialogInput(true);
	}
	SetComponentTickEnabled(true);
	Refresh();
	UE_LOG(LogTypicalShooter, Log, TEXT("Comic %s: %d pages"), *InComic.GetName(), Reading.PageCount);
}

void UComicScreenComponent::Close()
{
	if (!Comic)
	{
		return;
	}
	Comic = nullptr;
	Finished.Unbind();
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr; LocalPlayer && Viewport)
	{
		Viewport->RemoveViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef());
	}
	Screen.Reset();
	if (!bCovered)
	{
		SetDialogInput(false);
	}
	bCovered = false;
	SetComponentTickEnabled(false);
}

void UComicScreenComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Getting a pawn resets the ignored input (APlayerController::ClientRestart): hold the player again.
	if (AController* Controller = Cast<AController>(GetOwner()); Controller && !bCovered && !Controller->IsMoveInputIgnored())
	{
		Controller->SetIgnoreMoveInput(true);
		Controller->SetIgnoreLookInput(true);
	}
}

void UComicScreenComponent::Step(const int32 Direction)
{
	if (TakesInput())
	{
		Reading.Step(Direction);
		Refresh();
	}
}

void UComicScreenComponent::Confirm()
{
	if (TakesInput())
	{
		Reading.Confirm();
		Refresh();
	}
}

void UComicScreenComponent::Skip()
{
	if (TakesInput())
	{
		Reading.Skip();
		Refresh();
	}
}

void UComicScreenComponent::SetCovered(const bool bInCovered)
{
	if (Comic && bCovered != bInCovered)
	{
		bCovered = bInCovered;
		SetDialogInput(!bCovered);
	}
}

void UComicScreenComponent::BindInput(UEnhancedInputComponent& Input)
{
	if (const UInputAction* Navigate = GameInput::LoadAction(EGameInputAction::DialogNavigate))
	{
		Input.BindAction(Navigate, ETriggerEvent::Started, this, &UComicScreenComponent::HandleNavigate);
	}
	if (const UInputAction* ConfirmAction = GameInput::LoadAction(EGameInputAction::DialogConfirm))
	{
		Input.BindAction(ConfirmAction, ETriggerEvent::Started, this, &UComicScreenComponent::Confirm);
	}
	if (const UInputAction* Cancel = GameInput::LoadAction(EGameInputAction::DialogCancel))
	{
		Input.BindAction(Cancel, ETriggerEvent::Started, this, &UComicScreenComponent::Skip);
	}
}

void UComicScreenComponent::HandleNavigate(const FInputActionValue& Value)
{
	if (const float Direction = Value.Get<float>(); !FMath::IsNearlyZero(Direction))
	{
		Step(Direction > 0.f ? 1 : -1);
	}
}

void UComicScreenComponent::Refresh()
{
	const UStorySettings& Settings = *GetDefault<UStorySettings>();
	const FStoryComicPage& Page = Comic->Pages[Reading.Page];
	Screen->ShowPage(Page.Image, Page.Text, FText::Format(Settings.PageFormat, Reading.Page + 1, Reading.PageCount),
		Reading.bFinished ? Settings.WaitingText : Settings.Hints);
	if (Reading.bFinished)
	{
		// The callee may close the comic or play another one.
		FSimpleDelegate Told = MoveTemp(Finished);
		Finished.Unbind();
		Told.ExecuteIfBound();
	}
}

void UComicScreenComponent::SetDialogInput(const bool bEnabled)
{
	ModalScreenInput::Set(Cast<APlayerController>(GetOwner()), DialogIMC, GetDefault<UGameLoopSettings>()->DialogContextPriority, bEnabled);
}

void UComicScreenComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}
