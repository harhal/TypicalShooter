#include "Enemies/Types/SummonerBodyComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

void USummonerBodyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USummonerBodyComponent, State);
}

void USummonerBodyComponent::BeginPlay()
{
	Super::BeginPlay();
	OnStateChanged.Broadcast(State, true);
}

void USummonerBodyComponent::SetState(const ESummonerBodyState NewState)
{
	if (NewState != State)
	{
		State = NewState;
		GetOwner()->ForceNetUpdate();
		OnStateChanged.Broadcast(State, false);
	}
}

void USummonerBodyComponent::OnRep_State()
{
	if (HasBegunPlay()) // a state replicated earlier is told by BeginPlay
	{
		OnStateChanged.Broadcast(State, false);
	}
}
