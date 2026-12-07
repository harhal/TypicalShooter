#include "LevelGen/LevelExit.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/LevelBiome.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ALevelExit::ALevelExit()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Door = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Door"));
	Door->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Door->SetStaticMesh(Cube.Object);
	Door->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetSphereRadius(250.f);
	InteractionSphere->SetRelativeLocation(FVector(-200.f, 0.f, 100.f));
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);

	ClosedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	OpenMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
}

void ALevelExit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelExit, NextParams);
	DOREPLIFETIME(ALevelExit, bOpen);
}

void ALevelExit::Open()
{
	if (!HasAuthority() || bOpen)
	{
		return;
	}
	bOpen = true;
	UpdateDoor();
	UE_LOG(LogTypicalShooter, Log, TEXT("%s opened: %s"), *GetName(), *GetInteractionName_Implementation().ToString());
}

void ALevelExit::Interact_Implementation(const EInteractionType InteractionType)
{
	// Clients reach the server through the player controller (rebuild iteration).
	if (!HasAuthority())
	{
		return;
	}
	if (!bOpen)
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s is locked"), *GetName());
		return;
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s used"), *GetName());
	Used.Broadcast(this);
}

FText ALevelExit::GetInteractionName_Implementation() const
{
	const FText Biome = NextParams.Biome ? NextParams.Biome->DisplayName : FText::GetEmpty();
	const FText Destination = NextParams.RewardName.IsEmpty() ? Biome : FText::Format(INVTEXT("{0} · {1}"), Biome, NextParams.RewardName);
	return bOpen ? Destination : FText::Format(INVTEXT("{0} (locked)"), Destination);
}

void ALevelExit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// The engine cube is 100 cm with its pivot in the centre.
	Door->SetRelativeLocation(FVector(0.f, 0.f, DoorSize.Y / 2.f));
	Door->SetRelativeScale3D(FVector(0.2f, DoorSize.X / 100.f, DoorSize.Y / 100.f));
	UpdateDoor();
}

void ALevelExit::OnRep_Open()
{
	UpdateDoor();
}

void ALevelExit::UpdateDoor()
{
	Door->SetMaterial(0, (bOpen ? OpenMaterial : ClosedMaterial).LoadSynchronous());
}
