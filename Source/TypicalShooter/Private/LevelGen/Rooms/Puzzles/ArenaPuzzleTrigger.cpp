#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"

#include "LevelGen/States/LevelStateComponent.h"
#include "Net/UnrealNetwork.h"

AArenaPuzzleTrigger::AArenaPuzzleTrigger()
{
	bReplicates = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Sealed, ETileState::AwaitingPower});
}

void AArenaPuzzleTrigger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaPuzzleTrigger, Tint);
}

void AArenaPuzzleTrigger::BeginPlay()
{
	Super::BeginPlay();
	OnTileStateChanged(GetTileState(), true);
	OnCountedChanged(IsCounted(), true);
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { OnTileStateChanged(GetTileState(), false); });
	States->GetPoweringChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*) { OnCountedChanged(IsCounted(), false); });
}

bool AArenaPuzzleTrigger::IsCounted() const
{
	return States->IsPowering();
}

ETileState AArenaPuzzleTrigger::GetTileState() const
{
	return States->GetState();
}

bool AArenaPuzzleTrigger::RequestCount()
{
	if (HasAuthority() && States->CanUse())
	{
		States->SetPowering(true);
	}
	return IsCounted();
}

void AArenaPuzzleTrigger::ResetTrigger()
{
	OnReset();
	States->SetPowering(false);
}

void AArenaPuzzleTrigger::OnUsed_Implementation()
{
	RequestCount();
}

void AArenaPuzzleTrigger::OnCountedChanged_Implementation(bool bNowCounted, bool bInstant)
{
}

void AArenaPuzzleTrigger::OnTileStateChanged_Implementation(ETileState NewState, bool bInstant)
{
}
