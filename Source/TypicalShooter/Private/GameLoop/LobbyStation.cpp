#include "GameLoop/LobbyStation.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "LobbyStation"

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
	switch (Kind)
	{
	case ELobbyStationKind::MetaShop: return LOCTEXT("MetaShop", "Meta shop");
	case ELobbyStationKind::Wardrobe: return LOCTEXT("Wardrobe", "Wardrobe");
	case ELobbyStationKind::Npc: return LOCTEXT("Npc", "Colleague");
	case ELobbyStationKind::Archive: return LOCTEXT("Archive", "Archive");
	case ELobbyStationKind::Contracts: return LOCTEXT("Contracts", "Contracts");
	default: return FText::GetEmpty();
	}
}

ALobbyStation::ALobbyStation()
{
	PrimaryActorTick.bCanEverTick = false;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Body->SetStaticMesh(Cube.Object);
	}
	Body->SetRelativeScale3D(FVector(1.f, 1.f, 1.5f));
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(Body);
	InteractionSphere->SetSphereRadius(150.f);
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

#undef LOCTEXT_NAMESPACE
