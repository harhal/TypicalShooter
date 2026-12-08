#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"

AArenaButtonTrigger::AArenaButtonTrigger()
{
	Kind = EArenaTriggerKind::Button;
	Body->SetRelativeScale3D(FVector(0.2f, 0.4f, 0.4f));
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetUsingAbsoluteScale(true);
	InteractionSphere->SetSphereRadius(150.f);
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
}

void AArenaButtonTrigger::Interact_Implementation(EInteractionType InteractionType)
{
	if (HasAuthority())
	{
		MarkCounted();
	}
}

FText AArenaButtonTrigger::GetInteractionName_Implementation() const
{
	return IsCounted() ? FText::Format(NSLOCTEXT("TypicalShooter", "ArenaButtonPressed", "{0} · pressed"), DisplayName) : DisplayName;
}
