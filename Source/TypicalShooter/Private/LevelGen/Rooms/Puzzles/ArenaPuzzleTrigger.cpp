#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AArenaPuzzleTrigger::AArenaPuzzleTrigger()
{
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetStaticMesh(Cube.Object);
	Body->SetRelativeScale3D(FVector(0.4f, 0.4f, 0.8f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
	RootComponent = Body;
	IdleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	CountedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
}

void AArenaPuzzleTrigger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaPuzzleTrigger, bCounted);
}

void AArenaPuzzleTrigger::BeginPlay()
{
	Super::BeginPlay();
	UpdateLook();
}

void AArenaPuzzleTrigger::ResetTrigger()
{
	bCounted = false;
	OnReset();
	UpdateLook();
}

bool AArenaPuzzleTrigger::MarkCounted()
{
	if (!HasAuthority() || !bArmed || bCounted)
	{
		return false;
	}
	bCounted = true;
	UpdateLook();
	Counted.Broadcast(this);
	return true;
}

void AArenaPuzzleTrigger::UpdateLook()
{
	Body->SetMaterial(0, (bCounted ? CountedMaterial : IdleMaterial).LoadSynchronous());
}

void AArenaPuzzleTrigger::OnRep_Counted()
{
	UpdateLook();
}
