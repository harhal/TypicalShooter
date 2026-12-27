#include "GameLoop/RunSession.h"

#include "Engine/World.h"
#include "GameLoop/GameLoopSettings.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RunSpectatorComponent.h"
#include "GameLoop/RunOutcomeNoticeComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Meta/MetaProgressSubsystem.h"
#include "Story/StoryChapter.h"
#include "Story/StoryChapters.h"
#include "TimerManager.h"
#include "TypicalShooter.h"

namespace RunSessionCVars
{
	static TAutoConsoleVariable<bool> CVarPlayersMortal(TEXT("TypicalShooter.GameLoop.PlayersMortal"), true,
		TEXT("Players die in a run when their health runs out (0 = immortal; for tests and debugging)."));
}

bool URunSession::ArePlayersMortal()
{
	return RunSessionCVars::CVarPlayersMortal.GetValueOnGameThread();
}

void URunSession::SetPlayersMortal(const bool bMortal)
{
	RunSessionCVars::CVarPlayersMortal->Set(bMortal, ECVF_SetByCode);
}

void URunSession::BeginRun()
{
	bRunActive = true;
	Outcome = ERunOutcome::None;
	for (const TWeakObjectPtr<UPlayerLifeComponent>& Life : Lives)
	{
		if (Life.IsValid())
		{
			Life->SetMortal(ArePlayersMortal());
		}
	}
}

void URunSession::PickChapter(const TConstArrayView<TObjectPtr<const UStoryChapter>> Chapters)
{
	const UMetaProgressSubsystem* Meta = UMetaProgressSubsystem::Get(this);
	Chapter = StoryChapters::PickCurrent(Chapters, Meta ? Meta->GetStoryEvents() : FGameplayTagContainer());
}

void URunSession::WinRun()
{
	if (bRunActive)
	{
		Decide(ERunOutcome::Won);
	}
}

bool URunSession::WillReturnToLobby() const
{
	return !GetDefault<UGameLoopSettings>()->GetLobbyURL().IsEmpty();
}

void URunSession::ReturnToLobby()
{
	const FString URL = GetDefault<UGameLoopSettings>()->GetLobbyURL();
	UE_LOG(LogTypicalShooter, Log, TEXT("Run over: back to the lobby %s"), *URL);
	if (TravelOverride)
	{
		TravelOverride(URL);
	}
	else
	{
		GetWorld()->ServerTravel(URL);
	}
}

void URunSession::RegisterLife(UPlayerLifeComponent& Life)
{
	Lives.RemoveAll([](const TWeakObjectPtr<UPlayerLifeComponent>& Known) { return !Known.IsValid(); });
	Lives.AddUnique(&Life);
	Life.GetDiedDelegate().AddUObject(this, &URunSession::OnPlayerDied);
	if (bRunActive)
	{
		Life.SetMortal(ArePlayersMortal());
	}
}

URunSession* URunSession::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<URunSession>() : nullptr;
}

TArray<AActor*> URunSession::GetAlivePlayers() const
{
	TArray<AActor*> Result;
	for (const TWeakObjectPtr<UPlayerLifeComponent>& Life : Lives)
	{
		if (Life.IsValid() && !Life->IsDead())
		{
			Result.Add(Life->GetOwner());
		}
	}
	return Result;
}

void URunSession::UpdateSpectators() const
{
	for (const TWeakObjectPtr<UPlayerLifeComponent>& Life : Lives)
	{
		const APawn* Pawn = Life.IsValid() && Life->IsDead() ? Cast<APawn>(Life->GetOwner()) : nullptr;
		if (URunSpectatorComponent* Spectator = Pawn ? URunSpectatorComponent::Find(Pawn->GetController()) : nullptr)
		{
			Spectator->Watch(0);
		}
	}
}

void URunSession::OnPlayerDied(UPlayerLifeComponent& Life)
{
	UpdateSpectators();
	if (bRunActive && AreAllPlayersDead())
	{
		Decide(ERunOutcome::Lost);
	}
}

bool URunSession::AreAllPlayersDead() const
{
	for (const TWeakObjectPtr<UPlayerLifeComponent>& Life : Lives)
	{
		if (Life.IsValid() && !Life->IsDead())
		{
			return false;
		}
	}
	return true;
}

void URunSession::Decide(const ERunOutcome InOutcome)
{
	if (Outcome != ERunOutcome::None)
	{
		return;
	}
	Outcome = InOutcome;
	UE_LOG(LogTypicalShooter, Log, TEXT("Run %s"), InOutcome == ERunOutcome::Won ? TEXT("won: the contract's terms change")
		: TEXT("lost: the overtime clause takes effect"));
	OutcomeDelegate.Broadcast(Outcome);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (URunOutcomeNoticeComponent* Notice = URunOutcomeNoticeComponent::Find(It->Get()))
		{
			Notice->NotifyOutcome(Outcome);
		}
	}
	if (WillReturnToLobby())
	{
		const float Delay = GetDefault<UGameLoopSettings>()->RunEndDelay;
		GetWorld()->GetTimerManager().SetTimer(ReturnTimer, FTimerDelegate::CreateUObject(this, &URunSession::ReturnToLobby),
			FMath::Max(Delay, KINDA_SMALL_NUMBER), false);
	}
}
