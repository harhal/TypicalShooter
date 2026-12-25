#include "Enemies/Types/BufferBodyComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

UBufferBodyComponent::UBufferBodyComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBufferBodyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBufferBodyComponent, Reaction);
}

void UBufferBodyComponent::BeginPlay()
{
	Super::BeginPlay();
	Telegraph = GetOwner()->FindComponentByClass<UEnemyTelegraphComponent>();
	GatherParts();
	UpdateLinkParts();
	OnReactionChanged.Broadcast(Reaction, true);
}

void UBufferBodyComponent::GatherParts()
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Mesh)
	{
		return;
	}
	TInlineComponentArray<USkeletalMeshComponent*> Parts(GetOwner());
	for (USkeletalMeshComponent* Part : Parts)
	{
		if (Part != Mesh)
		{
			Part->SetLeaderPoseComponent(Mesh);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			if (Part->ComponentHasTag(LinkPartsTag))
			{
				LinkParts.Add(Part);
			}
		}
	}
}

bool UBufferBodyComponent::IsLinked() const
{
	return Telegraph && Telegraph->GetKind() == EEnemyTelegraphKind::Link;
}

void UBufferBodyComponent::UpdateLinkParts() const
{
	for (USkeletalMeshComponent* Part : LinkParts)
	{
		Part->SetVisibility(IsLinked());
	}
}

void UBufferBodyComponent::SetReaction(const EBufferBodyReaction NewReaction)
{
	if (NewReaction != Reaction)
	{
		Reaction = NewReaction;
		GetOwner()->ForceNetUpdate();
		OnReactionChanged.Broadcast(Reaction, false);
	}
}

void UBufferBodyComponent::OnRep_Reaction()
{
	if (HasBegunPlay()) // a reaction replicated earlier is told by BeginPlay
	{
		OnReactionChanged.Broadcast(Reaction, false);
	}
}

void UBufferBodyComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateLinkParts();
}
