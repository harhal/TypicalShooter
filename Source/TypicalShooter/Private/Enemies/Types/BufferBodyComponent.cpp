#include "Enemies/Types/BufferBodyComponent.h"

#include "Animation/DeathRagdoll.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"

UBufferBodyComponent::UBufferBodyComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UBufferBodyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBufferBodyComponent, Reaction);
}

void UBufferBodyComponent::BeginPlay()
{
	Super::BeginPlay();
	UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>();
	if (Receiver && GetOwner()->HasAuthority())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &UBufferBodyComponent::HandleDamage);
	}
}

void UBufferBodyComponent::SetReaction(const EBufferBodyReaction NewReaction)
{
	if (NewReaction != Reaction)
	{
		Reaction = NewReaction;
		GetOwner()->ForceNetUpdate();
	}
}

void UBufferBodyComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	const FVector Direction = DeathRagdoll::PushDirection(Hit);
	if (!Direction.IsZero())
	{
		MulticastPushChair(Direction, Damage.GetTotal());
	}
}

void UBufferBodyComponent::MulticastPushChair_Implementation(const FVector_NetQuantizeNormal Direction, const float Damage)
{
	Chair.Push(GetOwner()->GetActorRotation().UnrotateVector(Direction), Damage, Rocking);
}

void UBufferBodyComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Chair.Step(DeltaTime, Rocking);
}
