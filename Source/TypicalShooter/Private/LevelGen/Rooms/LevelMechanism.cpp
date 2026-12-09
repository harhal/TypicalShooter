#include "LevelGen/Rooms/LevelMechanism.h"

#include "InventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "PowerGrid/PowerSourceResource.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"
#include "UObject/ConstructorHelpers.h"

ALevelMechanism::ALevelMechanism(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = true;
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetStaticMesh(Cube.Object);
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.2f));
	Body->SetRelativeLocation(FVector(0.f, 0.f, 60.f));
	if (!RootComponent)
	{
		RootComponent = SphereCollision;
	}
	Body->SetupAttachment(RootComponent);
	// Over the body (top at 120 cm).
	Lamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(RootComponent);
	Lamps->SetRelativeLocation(FVector(0.f, 0.f, 145.f));
	InventoryComponent->SetGridRadius(1);
	DisplayName = NSLOCTEXT("TypicalShooter", "LevelMechanismName", "Mechanism");
	InactiveMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	ActiveMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
}

void ALevelMechanism::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelMechanism, bActive);
}

void ALevelMechanism::BeginPlay()
{
	Super::BeginPlay();
	UpdateBody();
	if (HasAuthority())
	{
		InventoryComponent->GetLayoutChangedDelegate().AddWeakLambda(this, [this](UInventoryComponent*, const FInventoryLayoutChange&) { Refresh(); });
		Refresh();
	}
}

void ALevelMechanism::Refresh()
{
	const bool bNow = PowerSourceResource::FindItems(*InventoryComponent, Resource, ResourceCount).Num() >= ResourceCount;
	if (bNow != bActive)
	{
		bActive = bNow;
		UpdateBody();
		ActiveChanged.Broadcast(this);
	}
}

FText ALevelMechanism::GetInteractionName_Implementation() const
{
	if (bActive)
	{
		return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismActive", "{0} · active"), DisplayName);
	}
	const FText What = Resource == EPowerSourceRefill::Battery
		? NSLOCTEXT("TypicalShooter", "LevelMechanismBattery", "a charged battery")
		: NSLOCTEXT("TypicalShooter", "LevelMechanismSoul", "a soul");
	return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismNeeds", "{0} · needs {1}"), DisplayName, What);
}

void ALevelMechanism::OnRep_Active()
{
	UpdateBody();
}

void ALevelMechanism::UpdateBody()
{
	Body->SetMaterial(0, (bActive ? ActiveMaterial : InactiveMaterial).LoadSynchronous());
	Lamps->SetState(StateIndicatorMapping::ForMechanism(bActive));
}
