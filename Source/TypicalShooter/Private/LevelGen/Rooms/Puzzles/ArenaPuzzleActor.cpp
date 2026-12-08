#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"

AArenaPuzzle::AArenaPuzzle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArenaPuzzle::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority())
	{
		return;
	}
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
			Mechanism->GetActiveChangedDelegate().AddWeakLambda(this, [this](ALevelMechanism*) { CountMechanisms(); });
		}
	}
	if (IsValid(Arena))
	{
		Arena->GetFightOverDelegate().AddUObject(this, &AArenaPuzzle::OnArenaFightOver);
		if (Arena->IsCleared())
		{
			Activate();
		}
	}
}

void AArenaPuzzle::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (TimerEnd >= 0.f && GetWorld()->GetTimeSeconds() >= TimerEnd)
	{
		TimeOut();
	}
}

int32 AArenaPuzzle::GetTriggerCount() const
{
	return Mechanisms.IsEmpty() ? Triggers.Num() : Mechanisms.Num();
}

float AArenaPuzzle::GetTimeLeft() const
{
	return TimerEnd >= 0.f ? FMath::Max(0.f, TimerEnd - GetWorld()->GetTimeSeconds()) : 0.f;
}

void AArenaPuzzle::OnArenaFightOver(ALevelArena* Over)
{
	if (State == EArenaPuzzleState::Waiting)
	{
		Activate();
	}
	else if (State == EArenaPuzzleState::FollowUp)
	{
		// The follow-up could not start while another fight went on: start it now; otherwise it is won.
		bFollowUpStarted ? Solve() : StartFollowUp();
	}
}

void AArenaPuzzle::Activate()
{
	State = EArenaPuzzleState::Active;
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
	if (State != EArenaPuzzleState::Active)
	{
		return;
	}
	++CountedCount;
	if (CountedCount == 1 && ArenaPuzzles::IsTimed(Spec.Kind) && Spec.TimeLimit > 0.f)
	{
		TimerEnd = GetWorld()->GetTimeSeconds() + Spec.TimeLimit;
		SetActorTickEnabled(true);
	}
	if (CountedCount >= GetTriggerCount())
	{
		OnAllCounted();
	}
}

void AArenaPuzzle::CountMechanisms()
{
	if (State != EArenaPuzzleState::Active || Mechanisms.IsEmpty())
	{
		return;
	}
	CountedCount = Mechanisms.FilterByPredicate([](const ALevelMechanism* Mechanism) { return IsValid(Mechanism) && Mechanism->IsActive(); }).Num();
	if (CountedCount >= GetTriggerCount())
	{
		OnAllCounted();
	}
}

void AArenaPuzzle::OnAllCounted()
{
	TimerEnd = -1.f;
	SetActorTickEnabled(false);
	for (AArenaPuzzleTrigger* Trigger : Triggers)
	{
		if (IsValid(Trigger))
		{
			Trigger->SetArmed(false);
		}
	}
	if (Spec.FollowUp == EArenaPuzzleFollowUp::None || FollowUpWaves.IsEmpty() || !IsValid(Arena))
	{
		Solve();
		return;
	}
	State = EArenaPuzzleState::FollowUp;
	StartFollowUp();
}

void AArenaPuzzle::StartFollowUp()
{
	// Set first: with waves turned off the fight is over (and the delegate fires) inside StartFight.
	bFollowUpStarted = true;
	bFollowUpStarted = Arena->StartFight(FollowUpWaves) || State != EArenaPuzzleState::FollowUp;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: all triggers counted, follow-up %s"), *GetName(), bFollowUpStarted ? TEXT("starts") : TEXT("waits for the fight"));
}

void AArenaPuzzle::TimeOut()
{
	TimerEnd = -1.f;
	SetActorTickEnabled(false);
	CountedCount = 0;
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
	State = EArenaPuzzleState::Solved;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: solved"), *GetName());
	Solved.Broadcast(this);
}
