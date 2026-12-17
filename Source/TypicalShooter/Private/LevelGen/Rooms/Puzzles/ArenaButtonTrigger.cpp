#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/States/LevelStateComponent.h"

AArenaButtonTrigger::AArenaButtonTrigger()
{
	Kind = EArenaTriggerKind::Button;
	// A console with the button on top.
	SetBodySize(FVector(40.f, 50.f, 100.f));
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
	return IsCounted() ? FText::Format(NSLOCTEXT("TypicalShooter", "ArenaButtonPressed", "{0} · pressed"), DisplayName) : States->AddStateTo(DisplayName);
}
