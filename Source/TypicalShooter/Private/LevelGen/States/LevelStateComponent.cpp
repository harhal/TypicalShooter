#include "LevelGen/States/LevelStateComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

ULevelStateComponent::ULevelStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void ULevelStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ULevelStateComponent, Conditions);
	DOREPLIFETIME(ULevelStateComponent, bPowering);
	DOREPLIFETIME(ULevelStateComponent, Sources);
	DOREPLIFETIME(ULevelStateComponent, Targets);
	DOREPLIFETIME(ULevelStateComponent, LinkOffset);
}

FText ULevelStateComponent::AddStateTo(const FText& Name) const
{
	switch (GetState())
	{
	case ETileState::Broken: return FText::Format(NSLOCTEXT("TypicalShooter", "LevelStateBroken", "{0} · broken"), Name);
	case ETileState::Sealed: return FText::Format(NSLOCTEXT("TypicalShooter", "LevelStateSealed", "{0} · sealed"), Name);
	case ETileState::AwaitingPower: return FText::Format(NSLOCTEXT("TypicalShooter", "LevelStateNoPower", "{0} · no power"), Name);
	default: return Name;
	}
}

void ULevelStateComponent::SetBroken(const bool bBroken)
{
	FTileConditions New = Conditions;
	New.bBroken = bBroken;
	SetConditions(New);
}

void ULevelStateComponent::SetFight(const bool bFight)
{
	FTileConditions New = Conditions;
	New.bFight = bFight;
	SetConditions(New);
}

void ULevelStateComponent::SetPowering(const bool bInPowering)
{
	if (bPowering != bInPowering)
	{
		bPowering = bInPowering;
		PoweringChanged.Broadcast(this);
	}
}

void ULevelStateComponent::SetNeedsPower(const bool bInNeedsPower)
{
	bNeedsPower = bInNeedsPower;
	RefreshPower();
}

bool ULevelStateComponent::AddSource(ULevelStateComponent* Source)
{
	if (!Source || Sources.Contains(Source) || DependsOnThis(*Source))
	{
		return false;
	}
	Sources.Add(Source);
	Source->Targets.Add(this);
	Source->GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { RefreshPower(); });
	RefreshPower();
	SourcesChanged.Broadcast(this);
	return true;
}

FVector ULevelStateComponent::GetLinkPoint() const
{
	return GetOwner()->GetActorTransform().TransformPosition(LinkOffset);
}

bool ULevelStateComponent::DependsOnThis(const ULevelStateComponent& Source) const
{
	// No rings exist, so the walk ends.
	return &Source == this || Source.Sources.ContainsByPredicate([this](const ULevelStateComponent* Next) { return IsValid(Next) && DependsOnThis(*Next); });
}

void ULevelStateComponent::SetConditions(const FTileConditions& InConditions)
{
	const ETileState Old = GetState();
	Conditions = InConditions;
	if (GetState() != Old)
	{
		StateChanged.Broadcast(this);
	}
}

void ULevelStateComponent::RefreshPower()
{
	FTileConditions New = Conditions;
	New.bPowered = Sources.IsEmpty() ? !bNeedsPower : !Sources.ContainsByPredicate([](const ULevelStateComponent* Source) { return !IsValid(Source) || !Source->IsPowering(); });
	SetConditions(New);
}

void ULevelStateComponent::OnRep_Conditions(const FTileConditions& Old)
{
	if (TileStates::Resolve(Old, SupportedStates) != GetState())
	{
		StateChanged.Broadcast(this);
	}
}

void ULevelStateComponent::OnRep_Powering()
{
	PoweringChanged.Broadcast(this);
}

void ULevelStateComponent::OnRep_Sources()
{
	SourcesChanged.Broadcast(this);
}
