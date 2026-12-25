#include "Enemies/Types/SummonerBodyComponent.h"

#include "Animation/DeathRagdoll.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"

USummonerBodyComponent::USummonerBodyComponent()
{
	SetIsReplicatedByDefault(true);
}

void USummonerBodyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(USummonerBodyComponent, State);
}

void USummonerBodyComponent::BeginPlay()
{
	Super::BeginPlay();
	UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>();
	if (Receiver && GetOwner()->HasAuthority())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &USummonerBodyComponent::HandleDamage);
	}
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

void USummonerBodyComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const FVector Direction = DeathRagdoll::PushDirection(Hit);
	if (!Direction.IsZero())
	{
		MulticastHit(Direction, Damage.GetTotal());
	}
}

void USummonerBodyComponent::MulticastHit_Implementation(const FVector_NetQuantizeNormal Direction, const float Damage)
{
	OnHit.Broadcast(GetOwner()->GetActorRotation().UnrotateVector(Direction), Damage);
}
