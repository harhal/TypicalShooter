#include "LevelGen/States/LevelPowerLampsComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/States/LevelPowerBeam.h"
#include "LevelGen/States/LevelStateComponent.h"

ULevelPowerLampsComponent::ULevelPowerLampsComponent()
{
	// Readable from across the arena (art direction: contrast).
	LampScale = FVector(0.35f);
	LampSpacing = 60.f;
}

void ULevelPowerLampsComponent::Follow(ULevelStateComponent& States)
{
	Followed = &States;
	Relink();
}

void ULevelPowerLampsComponent::ShowSources(const TArray<ULevelStateComponent*>& InSources)
{
	Followed.Reset();
	Roots = TArray<TWeakObjectPtr<ULevelStateComponent>>(InSources);
	Relink();
}

bool ULevelPowerLampsComponent::IsShowing(const ULevelStateComponent& Source) const
{
	return Shown.Contains(&Source);
}

void ULevelPowerLampsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Unlink();
	if (Beam.IsValid())
	{
		Beam->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

void ULevelPowerLampsComponent::Unlink()
{
	for (const TWeakObjectPtr<ULevelStateComponent>& States : Linked)
	{
		if (States.IsValid())
		{
			States->GetSourcesChangedDelegate().RemoveAll(this);
			States->GetPoweringChangedDelegate().RemoveAll(this);
			if (AArenaPuzzle* Puzzle = Cast<AArenaPuzzle>(States->GetOwner()))
			{
				Puzzle->GetProgressChangedDelegate().RemoveAll(this);
			}
		}
	}
	Linked.Reset();
	Shown.Reset();
}

void ULevelPowerLampsComponent::Relink()
{
	Unlink();
	if (Followed.IsValid())
	{
		Linked.Add(Followed);
		Followed->GetSourcesChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { Relink(); });
		Roots = TArray<TWeakObjectPtr<ULevelStateComponent>>(Followed->GetSources());
	}
	for (const TWeakObjectPtr<ULevelStateComponent>& Root : Roots)
	{
		if (Root.IsValid())
		{
			AddShown(*Root);
		}
	}
	Refresh();
}

void ULevelPowerLampsComponent::AddShown(ULevelStateComponent& Source)
{
	if (Linked.Contains(&Source))
	{
		return;
	}
	Linked.Add(&Source);
	Source.GetSourcesChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { Relink(); });
	if (AArenaPuzzle* Puzzle = Cast<AArenaPuzzle>(Source.GetOwner()))
	{
		if (!IsOnOwnSide(Source))
		{
			return;
		}
		Shown.Add(&Source);
		Puzzle->GetProgressChangedDelegate().AddWeakLambda(this, [this](AArenaPuzzle*) { Refresh(); });
		for (ULevelStateComponent* Trigger : Source.GetSources())
		{
			if (IsValid(Trigger) && Trigger->GetOwner()->IsA<AArenaPuzzleTrigger>())
			{
				Linked.Add(Trigger);
				Trigger->GetPoweringChangedDelegate().AddUObject(this, &ULevelPowerLampsComponent::OnTriggerChanged, TWeakObjectPtr<AArenaPuzzle>(Puzzle));
			}
		}
	}
	else if (Source.GetOwner()->IsA<ALevelMechanism>())
	{
		if (IsOnOwnSide(Source))
		{
			Shown.Add(&Source);
			Source.GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { Refresh(); });
		}
	}
	else
	{
		for (ULevelStateComponent* Next : Source.GetSources())
		{
			if (IsValid(Next))
			{
				AddShown(*Next);
			}
		}
	}
}

bool ULevelPowerLampsComponent::IsOnOwnSide(const ULevelStateComponent& Source) const
{
	const FTransform& Owner = GetOwner()->GetActorTransform();
	return !bOwnSideOnly || Owner.InverseTransformPosition(Source.GetOwner()->GetActorLocation()).X * Owner.InverseTransformPosition(GetComponentLocation()).X > 0.0;
}

void ULevelPowerLampsComponent::Refresh()
{
	TArray<EArenaLampState> LampStates;
	TArray<float> Intervals;
	for (const TWeakObjectPtr<const ULevelStateComponent>& Source : Shown)
	{
		if (!Source.IsValid())
		{
			continue;
		}
		if (const AArenaPuzzle* Puzzle = Cast<AArenaPuzzle>(Source->GetOwner()))
		{
			Puzzle->AddLamps(LampStates, Intervals);
		}
		else
		{
			LampStates.Add(Source->IsPowering() ? EArenaLampState::On : EArenaLampState::Off);
			Intervals.Add(0.f);
		}
	}
	SetProgress(LampStates, Intervals);
}

int32 ULevelPowerLampsComponent::GetFirstLamp(const AArenaPuzzle& Puzzle) const
{
	int32 First = 0;
	for (const TWeakObjectPtr<const ULevelStateComponent>& Source : Shown)
	{
		if (!Source.IsValid())
		{
			continue;
		}
		const AArenaPuzzle* Other = Cast<AArenaPuzzle>(Source->GetOwner());
		if (Other == &Puzzle)
		{
			break;
		}
		First += Other ? Other->GetProgress().Triggers + (Other->GetProgress().bFollowUp ? 1 : 0) : 1;
	}
	return First;
}

void ULevelPowerLampsComponent::OnTriggerChanged(ULevelStateComponent* Trigger, const TWeakObjectPtr<AArenaPuzzle> Puzzle)
{
	if (!Trigger->IsPowering() || !Puzzle.IsValid() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const int32 Counted = Puzzle->GetStates()->GetSources().FilterByPredicate(
		[](const ULevelStateComponent* Source) { return IsValid(Source) && Source->IsPowering(); }).Num();
	const int32 Lamp = GetFirstLamp(*Puzzle) + Counted - 1;
	if (!GetLamps().IsValidIndex(Lamp))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Beam = GetWorld()->SpawnActor<ALevelPowerBeam>(Params);
	if (Beam.IsValid())
	{
		Beam->Show(Trigger->GetLinkPoint(), GetLamps()[Lamp]->GetComponentLocation(), true);
		Beam->SetLifeSpan(FMath::Max(BeamTime, UE_KINDA_SMALL_NUMBER));
	}
}
