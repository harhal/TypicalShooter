#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

#include "LevelGen/States/LevelStateSettings.h"
#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

AArenaPuzzle::AArenaPuzzle()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
}

void AArenaPuzzle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaPuzzle, Progress);
}

void AArenaPuzzle::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	States->LinkOffset = ULevelStateSettings::Get().GetLinkOffset();
}

void AArenaPuzzle::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		Progress.Triggers = GetTriggerCount();
		Progress.bFollowUp = Spec.FollowUp != EArenaPuzzleFollowUp::None && !FollowUpWaves.IsEmpty();
		Progress.TimeLimit = ArenaPuzzles::IsTimed(Spec.Kind) ? Spec.TimeLimit : 0.f;
		LinkSources();
		if (IsValid(Arena))
		{
			Arena->GetFightOverDelegate().AddUObject(this, &AArenaPuzzle::OnArenaFightOver);
		}
	}
	NotifyProgress();
	if (HasAuthority() && IsValid(Arena) && Arena->IsCleared())
	{
		Activate();
	}
}

void AArenaPuzzle::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && Progress.IsTiming() && GetSyncedTime() >= Progress.TimerEnd)
	{
		TimeOut();
	}
	NotifyProgress();
}

void AArenaPuzzle::LinkSources()
{
	for (AArenaPuzzleTrigger* Trigger : Triggers)
	{
		if (IsValid(Trigger))
		{
			States->AddSource(Trigger->GetStates());
			if (IsValid(Arena))
			{
				Trigger->GetStates()->AddSource(Arena->GetClearedPower());
				Arena->Objects.AddUnique(Trigger->GetStates());
			}
		}
	}
	for (ALevelMechanism* Mechanism : Mechanisms)
	{
		if (IsValid(Mechanism))
		{
			States->AddSource(Mechanism->GetStates());
		}
	}
	for (ULevelStateComponent* Source : States->GetSources())
	{
		Source->GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { Recount(); });
	}
}

int32 AArenaPuzzle::GetTriggerCount() const
{
	return Mechanisms.IsEmpty() ? Triggers.Num() : Mechanisms.Num();
}

float AArenaPuzzle::GetTimeLeft() const
{
	return Progress.IsTiming() ? FMath::Max(0.f, Progress.TimerEnd - GetSyncedTime()) : 0.f;
}

void AArenaPuzzle::OnArenaFightOver(ALevelArena* Over)
{
	if (Progress.State == EArenaPuzzleState::Waiting)
	{
		Activate();
	}
	else if (Progress.State == EArenaPuzzleState::FollowUp)
	{
		// The follow-up could not start while another fight went on: start it now; otherwise it is won.
		bFollowUpStarted ? Solve() : StartFollowUp();
	}
}

void AArenaPuzzle::Activate()
{
	SetState(EArenaPuzzleState::Active);
	Recount();
}

void AArenaPuzzle::Recount()
{
	if (Progress.State != EArenaPuzzleState::Active)
	{
		return;
	}
	const int32 Before = Progress.Counted;
	SetCounted(States->GetSources().FilterByPredicate([](const ULevelStateComponent* Source) { return IsValid(Source) && Source->IsPowering(); }).Num());
	if (Before == 0 && Progress.Counted > 0 && Progress.TimeLimit > 0.f)
	{
		SetTimer(GetSyncedTime() + Progress.TimeLimit);
	}
	if (Progress.Counted >= GetTriggerCount())
	{
		OnAllCounted();
	}
}

void AArenaPuzzle::OnAllCounted()
{
	SetTimer(-1.f);
	if (!Progress.bFollowUp || !IsValid(Arena))
	{
		Solve();
		return;
	}
	SetState(EArenaPuzzleState::FollowUp);
	StartFollowUp();
}

void AArenaPuzzle::StartFollowUp()
{
	// Set first: with waves turned off the fight is over (and the delegate fires) inside the call.
	bFollowUpStarted = true;
	bFollowUpStarted = Arena->StartFightWithAll(FollowUpWaves) || Progress.State != EArenaPuzzleState::FollowUp;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: all triggers counted, follow-up %s"), *GetName(), bFollowUpStarted ? TEXT("starts") : TEXT("waits for the fight"));
}

void AArenaPuzzle::TimeOut()
{
	SetTimer(-1.f);
	for (AArenaPuzzleTrigger* Trigger : Triggers)
	{
		if (IsValid(Trigger))
		{
			Trigger->ResetTrigger();
		}
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: time is up, the triggers reset"), *GetName());
}

void AArenaPuzzle::Solve()
{
	SetState(EArenaPuzzleState::Solved);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: solved"), *GetName());
	States->SetPowering(true);
}

void AArenaPuzzle::SetState(const EArenaPuzzleState State)
{
	Progress.State = State;
	NotifyProgress();
}

void AArenaPuzzle::SetCounted(const int32 Counted)
{
	Progress.Counted = Counted;
	NotifyProgress();
}

void AArenaPuzzle::SetTimer(const float End)
{
	Progress.TimerEnd = End;
	NotifyProgress();
}

float AArenaPuzzle::GetSyncedTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? static_cast<float>(GameState->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.f);
}

void AArenaPuzzle::OnRep_Progress()
{
	NotifyProgress();
}

void AArenaPuzzle::NotifyProgress()
{
	ProgressChanged.Broadcast(this);
	SetActorTickEnabled(Progress.IsTiming());
}

void AArenaPuzzle::AddLamps(TArray<EArenaLampState>& LampStates, TArray<float>& Intervals) const
{
	const TArray<EArenaLampState> Own = ArenaPuzzleLamps::GetStates(Progress);
	const float TimedInterval = ArenaPuzzleLamps::GetBlinkInterval(GetTimeLeft(), Progress.TimeLimit);
	for (int32 Index = 0; Index < Own.Num(); ++Index)
	{
		const bool bFollowUpLamp = Progress.bFollowUp && Index == Progress.Triggers;
		LampStates.Add(Own[Index]);
		Intervals.Add(bFollowUpLamp ? ULevelStateSettings::Get().PuzzleFollowUpBlink : TimedInterval);
	}
}
