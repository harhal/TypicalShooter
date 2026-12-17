#include "LevelGen/States/LevelPowerLinksComponent.h"

#include "Engine/World.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelPowerBeam.h"
#include "LevelGen/States/LevelStateComponent.h"

namespace LevelPowerLinks
{
	/** What Source gives power to; a puzzle has no look of its own: its targets stand for it. */
	void AddTargets(const ULevelStateComponent& Source, TArray<const ULevelStateComponent*>& Targets)
	{
		for (const ULevelStateComponent* Target : Source.GetTargets())
		{
			if (!IsValid(Target) || !IsValid(Target->GetOwner()))
			{
				continue;
			}
			if (Target->GetOwner()->IsA<AArenaPuzzle>())
			{
				AddTargets(*Target, Targets);
			}
			else
			{
				Targets.AddUnique(Target);
			}
		}
	}
}

ULevelPowerLinksComponent::ULevelPowerLinksComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void ULevelPowerLinksComponent::ShowLinksOf(const AActor* Selected)
{
	const ALevelMechanism* Mechanism = Cast<ALevelMechanism>(Selected);
	const ULevelStateComponent* States = IsValid(Mechanism) ? Mechanism->GetStates() : nullptr;
	TArray<const ULevelStateComponent*> Targets;
	if (States)
	{
		LevelPowerLinks::AddTargets(*States, Targets);
	}
	SetBeamCount(Targets.Num());
	for (int32 Index = 0; Index < Beams.Num(); ++Index)
	{
		Beams[Index]->Show(States->GetLinkPoint(), Targets[Index]->GetLinkPoint(), States->IsPowering());
	}
}

void ULevelPowerLinksComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetBeamCount(0);
	Super::EndPlay(EndPlayReason);
}

void ULevelPowerLinksComponent::SetBeamCount(const int32 Count)
{
	// A level rebuild may have taken some.
	Beams.RemoveAll([](const ALevelPowerBeam* Beam) { return !IsValid(Beam); });
	while (Beams.Num() > Count)
	{
		Beams.Pop()->Destroy();
	}
	while (Beams.Num() < Count)
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Beams.Add(GetWorld()->SpawnActor<ALevelPowerBeam>(Params));
	}
}
