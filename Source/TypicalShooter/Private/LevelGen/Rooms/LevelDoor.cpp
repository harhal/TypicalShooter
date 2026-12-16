#include "LevelGen/Rooms/LevelDoor.h"

#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"
#include "UObject/ConstructorHelpers.h"

namespace LevelDoorImpl
{
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");

	/** A cube component scaled to Size (the engine cube is 100 cm). */
	void Shape(UStaticMeshComponent& Box, const FVector& Center, const FVector& FullSize)
	{
		Box.SetRelativeLocation(Center);
		Box.SetRelativeScale3D(FullSize / 100.f);
	}
}

ALevelDoor::ALevelDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = SenseInterval;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(LevelDoorImpl::CubePath);
	UStaticMesh* Cube = CubeFinder.Object;
	auto MakeBox = [this, Cube](const FName Name)
	{
		UStaticMeshComponent* Box = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Box->SetupAttachment(RootComponent);
		Box->SetStaticMesh(Cube);
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		// Enemies path through auto doors (they open as they come); locked doors block physically.
		Box->SetCanEverAffectNavigation(false);
		return Box;
	};
	Panel = MakeBox(TEXT("Panel"));
	for (int32 Index = 0; Index < BarCount; ++Index)
	{
		Bars.Add(MakeBox(FName(*FString::Printf(TEXT("Bar%d"), Index))));
	}
	FrontLamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("FrontLamps"));
	FrontLamps->SetupAttachment(RootComponent);
	BackLamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("BackLamps"));
	BackLamps->SetupAttachment(RootComponent);
	auto MakeSlot = [this](const FName Name, const ELevelSlotKind Kind, const FVector& Location, const double Yaw)
	{
		ULevelSlotComponent* Slot = CreateDefaultSubobject<ULevelSlotComponent>(Name);
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
		Slot->Kinds = ULevelSlotComponent::MakeKinds({Kind});
	};
	MakeSlot(TEXT("PuzzleLampSlot"), ELevelSlotKind::Lamps, FVector(0.0, 0.0, Size.Y + LampSlotGap), 0.0);
	MakeSlot(TEXT("FrontMechanismSlot"), ELevelSlotKind::Mechanism, FVector(MechanismSlotDistance, 0.0, 0.0), 0.0);
	MakeSlot(TEXT("BackMechanismSlot"), ELevelSlotKind::Mechanism, FVector(-MechanismSlotDistance, 0.0, 0.0), 180.0);
	ClosedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	LockedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_DefaultColorway.MI_DefaultColorway")));
	SecretMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_Round.MI_PrototypeGrid_Gray_Round")));
}

void ALevelDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelDoor, State);
	DOREPLIFETIME(ALevelDoor, bOpen);
	DOREPLIFETIME(ALevelDoor, bArenaLocked);
	DOREPLIFETIME(ALevelDoor, bUnsealed);
	DOREPLIFETIME(ALevelDoor, bDestructible);
}

void ALevelDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	LevelDoorImpl::Shape(*Panel, FVector(0.f, 0.f, Size.Y * 0.5f), FVector(Thickness, Size.X, Size.Y));
	for (int32 Index = 0; Index < Bars.Num(); ++Index)
	{
		const float Y = Size.X * ((Index + 0.5f) / Bars.Num() - 0.5f);
		LevelDoorImpl::Shape(*Bars[Index], FVector(0.f, Y, Size.Y * 0.5f), FVector(Thickness, Size.X / (Bars.Num() * 3.f), Size.Y));
	}
	FrontLamps->SetRelativeLocation(FVector(LampDepth, 0.f, Size.Y + LampHeight));
	BackLamps->SetRelativeLocation(FVector(-LampDepth, 0.f, Size.Y + LampHeight));
	UpdateVisuals();
}

void ALevelDoor::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		UpdateOpen();
	}
	UpdateVisuals();
}

void ALevelDoor::SetState(const ELevelDoorState InState)
{
	State = InState;
	bOpen = State == ELevelDoorState::Open;
	UpdateVisuals();
}

void ALevelDoor::SetArenaLocked(const bool bLocked)
{
	bArenaLocked = bLocked;
	UpdateOpen();
	UpdateVisuals();
}

void ALevelDoor::MakeDestructible()
{
	if (bDestructible)
	{
		return;
	}
	bDestructible = true;
	USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(this, TEXT("WallDurability"));
	Receiver->MaxDurability = DestructibleDurability;
	Receiver->GetDepletedDelegate().AddUObject(this, &ALevelDoor::Unseal);
	AddInstanceComponent(Receiver);
	Receiver->RegisterComponent();
	UpdateVisuals();
}

void ALevelDoor::Unseal()
{
	bUnsealed = true;
	UpdateOpen();
	UpdateVisuals();
}

bool ALevelDoor::IsAuto() const
{
	switch (State)
	{
	case ELevelDoorState::Unlocked: return true;
	case ELevelDoorState::Arena: return !bArenaLocked;
	case ELevelDoorState::Mechanism: return bUnsealed;
	default: return false;
	}
}

void ALevelDoor::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		UpdateOpen();
	}
}

void ALevelDoor::UpdateOpen()
{
	bool bShouldOpen = false;
	switch (State)
	{
	case ELevelDoorState::Open: bShouldOpen = true; break;
	case ELevelDoorState::Secret:
	case ELevelDoorState::Elevator: bShouldOpen = bUnsealed && !bArenaLocked; break;
	case ELevelDoorState::Broken: bShouldOpen = false; break;
	default: bShouldOpen = IsAuto() && IsPawnNear(); break;
	}
	// A fight in a block shuts every door of it, open doorways too (LevelGenerationRules A7).
	bShouldOpen &= !bArenaLocked;
	if (bShouldOpen != bOpen)
	{
		bOpen = bShouldOpen;
		UpdateVisuals();
	}
}

bool ALevelDoor::IsPawnNear() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	const FVector Here = GetActorLocation() + FVector(0.f, 0.f, Size.Y * 0.5f);
	for (TActorIterator<APawn> It(World); It; ++It)
	{
		const FVector Delta = It->GetActorLocation() - Here;
		if (FVector2D(Delta).SizeSquared() <= FMath::Square(OpenRadius) && FMath::Abs(Delta.Z) <= Size.Y)
		{
			return true;
		}
	}
	return false;
}

void ALevelDoor::OnRep_Door()
{
	UpdateVisuals();
}

void ALevelDoor::UpdateVisuals()
{
	const bool bBroken = State == ELevelDoorState::Broken;
	const bool bPanel = !bBroken && !bOpen;
	Panel->SetVisibility(bPanel);
	Panel->SetCollisionEnabled(bPanel ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	const bool bLockedLook = bArenaLocked || (bDestructible && !bUnsealed) || ((State == ELevelDoorState::Mechanism || State == ELevelDoorState::Elevator) && !bUnsealed);
	const TSoftObjectPtr<UMaterialInterface>& Material = State == ELevelDoorState::Secret && !bDestructible ? SecretMaterial : bLockedLook ? LockedMaterial : ClosedMaterial;
	Panel->SetMaterial(0, Material.LoadSynchronous());
	for (UStaticMeshComponent* Bar : Bars)
	{
		Bar->SetVisibility(bBroken);
		Bar->SetCollisionEnabled(bBroken ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Bar->SetMaterial(0, LockedMaterial.LoadSynchronous());
	}
	const EStateIndicator Indicator = StateIndicatorMapping::ForDoor(State, bArenaLocked, bUnsealed);
	FrontLamps->SetState(Indicator);
	BackLamps->SetState(Indicator);
}
