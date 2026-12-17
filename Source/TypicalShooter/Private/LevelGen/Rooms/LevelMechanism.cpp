#include "LevelGen/Rooms/LevelMechanism.h"

#include "InventoryComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Materials/MaterialInterface.h"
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
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
	States->Effort = 3;
	// Over the body (top at 120 cm).
	Lamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(RootComponent);
	Lamps->SetRelativeLocation(FVector(0.f, 0.f, 145.f));
	InventoryComponent->SetGridRadius(1);
	DisplayName = NSLOCTEXT("TypicalShooter", "LevelMechanismName", "Mechanism");
	IdleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
	PoweringMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
}

void ALevelMechanism::BeginPlay()
{
	Super::BeginPlay();
	auto Update = [this](ULevelStateComponent*)
	{
		UpdateLock();
		UpdateBody();
	};
	States->GetStateChangedDelegate().AddWeakLambda(this, Update);
	States->GetPoweringChangedDelegate().AddWeakLambda(this, Update);
	UpdateLock();
	UpdateBody();
	if (HasAuthority())
	{
		InventoryComponent->GetLayoutChangedDelegate().AddWeakLambda(this, [this](UInventoryComponent*, const FInventoryLayoutChange&) { Refresh(); });
		Refresh();
	}
}

void ALevelMechanism::Refresh()
{
	States->SetPowering(PowerSourceResource::FindItems(*InventoryComponent, Resource, ResourceCount).Num() >= ResourceCount);
}

bool ALevelMechanism::IsPowering() const
{
	return States->IsPowering();
}

FText ALevelMechanism::GetInteractionName_Implementation() const
{
	switch (States->GetState())
	{
	case ETileState::Broken: return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismBroken", "{0} · broken"), DisplayName);
	case ETileState::Sealed: return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismSealed", "{0} · sealed"), DisplayName);
	case ETileState::AwaitingPower: return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismNoPower", "{0} · no power"), DisplayName);
	default: break;
	}
	if (IsPowering())
	{
		return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismPowering", "{0} · powering"), DisplayName);
	}
	const FText What = Resource == EPowerSourceRefill::Battery
		? NSLOCTEXT("TypicalShooter", "LevelMechanismBattery", "a charged battery")
		: NSLOCTEXT("TypicalShooter", "LevelMechanismSoul", "a soul");
	return FText::Format(NSLOCTEXT("TypicalShooter", "LevelMechanismNeeds", "{0} · needs {1}"), DisplayName, What);
}

void ALevelMechanism::UpdateLock()
{
	InventoryComponent->SetLocked(!States->CanUse());
}

void ALevelMechanism::UpdateBody()
{
	Body->SetMaterial(0, (IsPowering() ? PoweringMaterial : IdleMaterial).LoadSynchronous());
	Lamps->SetState(StateIndicatorMapping::ForState(States->GetState()));
}
