#include "GameLoop/LobbyStation.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameLoop/GameLoopSettings.h"

EInteractionType LobbyStations::GetInteractionType(const ELobbyStationKind Kind)
{
	switch (Kind)
	{
	case ELobbyStationKind::MetaShop: return EInteractionType::Trade;
	case ELobbyStationKind::Wardrobe: return EInteractionType::Customize;
	case ELobbyStationKind::Npc: return EInteractionType::Talk;
	case ELobbyStationKind::Archive: return EInteractionType::Read;
	case ELobbyStationKind::Contracts: return EInteractionType::Review;
	default: return EInteractionType::None;
	}
}

FText LobbyStations::GetDefaultName(const ELobbyStationKind Kind)
{
	return GetDefault<UGameLoopSettings>()->StationNames.FindRef(Kind);
}

ALobbyStation::ALobbyStation()
{
	PrimaryActorTick.bCanEverTick = false;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(Body);
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
}

FText ALobbyStation::GetDisplayName() const
{
	return DisplayName.IsEmpty() ? LobbyStations::GetDefaultName(Kind) : DisplayName;
}

float ALobbyStation::GetReach() const
{
	return InteractionSphere->GetScaledSphereRadius() + ReachTolerance;
}

EInteractionType ALobbyStation::GetInteractionType_Implementation() const
{
	return LobbyStations::GetInteractionType(Kind);
}

void ALobbyStation::Interact_Implementation(const EInteractionType InteractionType)
{
	// The station's screen is opened by the interacting player's own controller (GameLoop R4).
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: interacted"), *GetName());
}

FText ALobbyStation::GetInteractionName_Implementation() const
{
	return GetDisplayName();
}
