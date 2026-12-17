#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "StateIndicators/StateIndicatorComponent.h"

AArenaPuzzle::AArenaPuzzle()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Indicator = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("Lamps"));
	Indicator->SetupAttachment(RootComponent);
}

void AArenaPuzzle::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaPuzzle, Progress);
}

void AArenaPuzzle::BeginPlay()
{
	Indicator->LampSpacing = LampSpacing;
	Indicator->LampScale = LampScale;
	Super::BeginPlay();
	if (HasAuthority())
	{
		Progress.Triggers = GetTriggerCount();
		Progress.bFollowUp = Spec.FollowUp != EArenaPuzzleFollowUp::None && !FollowUpWaves.IsEmpty();
		Progress.TimeLimit = ArenaPuzzles::IsTimed(Spec.Kind) ? Spec.TimeLimit : 0.f;
		for (AArenaPuzzleTrigger* Trigger : Triggers)
		{
			if (IsValid(Trigger))
			{
				Trigger->GetCountedDelegate().AddUObject(this, &AArenaPuzzle::OnTriggerCounted);
			}
		}
		for (ALevelMechanism* Mechanism : Mechanisms)
		{
			if (IsValid(Mechanism))
			{
				Mechanism->GetStates()->GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { CountMechanisms(); });
			}
		}
		if (IsValid(Arena))
		{
			Arena->GetFightOverDelegate().AddUObject(this, &AArenaPuzzle::OnArenaFightOver);
		}
	}
	UpdateLamps();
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
	UpdateLamps();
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
	for (AArenaPuzzleTrigger* Trigger : Triggers)
	{
		if (IsValid(Trigger))
		{
			Trigger->SetArmed(true);
		}
	}
	CountMechanisms();
}

void AArenaPuzzle::OnTriggerCounted(AArenaPuzzleTrigger* Trigger)
{
	if (Progress.State != EArenaPuzzleState::Active)
	{
		return;
	}
	SetCounted(Progress.Counted + 1);
	if (Progress.Counted == 1 && Progress.TimeLimit > 0.f)
	{
		SetTimer(GetSyncedTime() + Progress.TimeLimit);
	}
	if (Progress.Counted >= GetTriggerCount())
	{
		OnAllCounted();
	}
}

void AArenaPuzzle::CountMechanisms()
{
	if (Progress.State != EArenaPuzzleState::Active || Mechanisms.IsEmpty())
	{
		return;
	}
	SetCounted(Mechanisms.FilterByPredicate([](const ALevelMechanism* Mechanism) { return IsValid(Mechanism) && Mechanism->IsPowering(); }).Num());
	if (Progress.Counted >= GetTriggerCount())
	{
		OnAllCounted();
	}
}

void AArenaPuzzle::OnAllCounted()
{
	SetTimer(-1.f);
	for (AArenaPuzzleTrigger* Trigger : Triggers)
	{
		if (IsValid(Trigger))
		{
			Trigger->SetArmed(false);
		}
	}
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
	// Set first: with waves turned off the fight is over (and the delegate fires) inside StartFight.
	bFollowUpStarted = true;
	bFollowUpStarted = Arena->StartFight(FollowUpWaves) || Progress.State != EArenaPuzzleState::FollowUp;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: all triggers counted, follow-up %s"), *GetName(), bFollowUpStarted ? TEXT("starts") : TEXT("waits for the fight"));
}

void AArenaPuzzle::TimeOut()
{
	SetTimer(-1.f);
	SetCounted(0);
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
	Solved.Broadcast(this);
}

void AArenaPuzzle::SetState(const EArenaPuzzleState State)
{
	Progress.State = State;
	UpdateLamps();
}

void AArenaPuzzle::SetCounted(const int32 Counted)
{
	Progress.Counted = Counted;
	UpdateLamps();
}

void AArenaPuzzle::SetTimer(const float End)
{
	Progress.TimerEnd = End;
	UpdateLamps();
}

float AArenaPuzzle::GetSyncedTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? static_cast<float>(GameState->GetServerWorldTimeSeconds()) : (World ? World->GetTimeSeconds() : 0.f);
}

void AArenaPuzzle::OnRep_Progress()
{
	UpdateLamps();
}

void AArenaPuzzle::UpdateLamps()
{
	const TArray<EArenaLampState> States = ArenaPuzzleLamps::GetStates(Progress);
	const float TimedInterval = ArenaPuzzleLamps::GetBlinkInterval(GetTimeLeft(), Progress.TimeLimit);
	TArray<float> Intervals;
	for (int32 Index = 0; Index < States.Num(); ++Index)
	{
		const bool bFollowUpLamp = Progress.bFollowUp && Index == Progress.Triggers;
		Intervals.Add(bFollowUpLamp ? ArenaPuzzleLamps::FollowUpInterval : TimedInterval);
	}
	Indicator->SetProgress(States, Intervals);
	SetActorTickEnabled(Progress.IsTiming());
}

const TArray<TObjectPtr<UStaticMeshComponent>>& AArenaPuzzle::GetLamps() const
{
	return Indicator->GetLamps();
}
