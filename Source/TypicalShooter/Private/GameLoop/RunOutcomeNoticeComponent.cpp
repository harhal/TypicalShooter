#include "GameLoop/RunOutcomeNoticeComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/ComicScreenComponent.h"
#include "Meta/MetaProgressSubsystem.h"
#include "Story/StoryComic.h"
#include "Story/StoryComics.h"
#include "UI/Slate/RunEndScreen.h"
#include "GameLoop/GameLoopSettings.h"

namespace RunOutcomeNoticePrivate
{
	/** Above the HUD and the inventory screen. */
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

void URunOutcomeNoticeComponent::NotifyOutcome(const ERunOutcome InOutcome, const FGameplayTag Event, const bool bComic)
{
	ClientShowOutcome(InOutcome, Event, bComic);
}

void URunOutcomeNoticeComponent::ClientShowOutcome_Implementation(const ERunOutcome InOutcome, const FGameplayTag Event, const bool bComic)
{
	Outcome = InOutcome;
	if (UMetaProgressSubsystem* Progress = UMetaProgressSubsystem::Get(this))
	{
		Progress->AddStoryEvent(Event);
	}
	if (!bComic)
	{
		ShowScreen();
	}
	else if (!PlayComic(Event))
	{
		ServerFinishComic(); // nothing to read here: the others do not wait
	}
}

bool URunOutcomeNoticeComponent::PlayComic(const FGameplayTag Event)
{
	UComicScreenComponent* ComicScreen = UComicScreenComponent::Find(GetOwner());
	const UStoryComic* Comic = StoryComics::FindForEvent(Event);
	if (!ComicScreen || !Comic)
	{
		return false;
	}
	ComicScreen->Play(*Comic, FSimpleDelegate::CreateUObject(this, &URunOutcomeNoticeComponent::ServerFinishComic));
	return true;
}

void URunOutcomeNoticeComponent::ServerFinishComic_Implementation()
{
	if (URunSession* Session = URunSession::Get(this))
	{
		Session->FinishComic(*this);
	}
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
	Viewport->AddViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef(), GetDefault<UGameLoopSettings>()->RunEndLayer);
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
	if (URunSession* Session = EndPlayReason == EEndPlayReason::Destroyed ? URunSession::Get(this) : nullptr)
	{
		Session->FinishComic(*this); // the player left: the others do not wait
	}
	Super::EndPlay(EndPlayReason);
}
