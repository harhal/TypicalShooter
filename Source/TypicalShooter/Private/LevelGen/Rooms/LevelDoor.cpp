#include "LevelGen/Rooms/LevelDoor.h"

#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "LevelGen/Rooms/LevelPawnZone.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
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
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
	States->LinkOffset = FVector(0.0, 0.0, Size.Y * 0.5);
	Doorway = CreateDefaultSubobject<UBoxComponent>(TEXT("Doorway"));
	Doorway->SetupAttachment(RootComponent);
	LevelPawnZone::SetUp(*Doorway);
	Approach = CreateDefaultSubobject<USphereComponent>(TEXT("Approach"));
	Approach->SetupAttachment(RootComponent);
	LevelPawnZone::SetUp(*Approach);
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
	auto MakePowerLamps = [this](const FName Name)
	{
		ULevelPowerLampsComponent* Lamps = CreateDefaultSubobject<ULevelPowerLampsComponent>(Name);
		Lamps->SetupAttachment(RootComponent);
		Lamps->bOwnSideOnly = true;
		return Lamps;
	};
	FrontPowerLamps = MakePowerLamps(TEXT("FrontPowerLamps"));
	BackPowerLamps = MakePowerLamps(TEXT("BackPowerLamps"));
	auto MakeSlot = [this](const FName Name, const ELevelSlotKind Kind, const FVector& Location, const double Yaw)
	{
		ULevelSlotComponent* Slot = CreateDefaultSubobject<ULevelSlotComponent>(Name);
		Slot->SetupAttachment(RootComponent);
		Slot->SetRelativeLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
		Slot->Kinds = ULevelSlotComponent::MakeKinds({Kind});
	};
	MakeSlot(TEXT("FrontMechanismSlot"), ELevelSlotKind::Mechanism, FVector(MechanismSlotDistance, 0.0, 0.0), 0.0);
	MakeSlot(TEXT("BackMechanismSlot"), ELevelSlotKind::Mechanism, FVector(-MechanismSlotDistance, 0.0, 0.0), 180.0);
	ClosedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	LockedMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_DefaultColorway.MI_DefaultColorway")));
	RewardRoomWallMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_Round.MI_PrototypeGrid_Gray_Round")));
}

void ALevelDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelDoor, State);
	DOREPLIFETIME(ALevelDoor, bOpen);
	DOREPLIFETIME(ALevelDoor, bDestructible);
	DOREPLIFETIME(ALevelDoor, bHeldOpen);
}

void ALevelDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	const FVector Middle(0.f, 0.f, Size.Y * 0.5f);
	Doorway->SetRelativeLocation(Middle);
	Doorway->SetBoxExtent(FVector(Thickness, Size.X, Size.Y) * 0.5f);
	Approach->SetRelativeLocation(Middle);
	Approach->SetSphereRadius(OpenRadius);
	LevelDoorImpl::Shape(*Panel, FVector(0.f, 0.f, Size.Y * 0.5f), FVector(Thickness, Size.X, Size.Y));
	for (int32 Index = 0; Index < Bars.Num(); ++Index)
	{
		const float Y = Size.X * ((Index + 0.5f) / Bars.Num() - 0.5f);
		LevelDoorImpl::Shape(*Bars[Index], FVector(0.f, Y, Size.Y * 0.5f), FVector(Thickness, Size.X / (Bars.Num() * 3.f), Size.Y));
	}
	FrontLamps->SetRelativeLocation(FVector(LampDepth, 0.f, Size.Y + LampHeight));
	BackLamps->SetRelativeLocation(FVector(-LampDepth, 0.f, Size.Y + LampHeight));
	FrontPowerLamps->SetRelativeLocation(FVector(PowerLampDepth, 0.f, Size.Y + PowerLampHeight));
	BackPowerLamps->SetRelativeLocation(FVector(-PowerLampDepth, 0.f, Size.Y + PowerLampHeight));
	UpdateVisuals();
}

void ALevelDoor::BeginPlay()
{
	Super::BeginPlay();
	for (ULevelPowerLampsComponent* Lamps : GetPowerLamps())
	{
		Lamps->Follow(*States);
	}
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*)
	{
		Refresh();
		if (HasAuthority())
		{
			UpdateOpen();
		}
	});
	if (HasAuthority())
	{
		UpdateOpen();
	}
	UpdateVisuals();
	NotifyBlueprint(true);
}

TArray<ULevelPowerLampsComponent*> ALevelDoor::GetPowerLamps() const
{
	return {FrontPowerLamps, BackPowerLamps};
}

void ALevelDoor::SetState(const ELevelDoorState InState)
{
	State = InState;
	States->SetBroken(State == ELevelDoorState::Broken);
	States->SetNeedsPower(State == ELevelDoorState::Mechanism || State == ELevelDoorState::RewardRoomWall || State == ELevelDoorState::Elevator);
	bOpen = State == ELevelDoorState::Open;
	UpdateVisuals();
}

void ALevelDoor::SetHeldOpen(const bool bHeld)
{
	if (bHeldOpen != bHeld)
	{
		bHeldOpen = bHeld;
		ApplyHeldOpen();
		Refresh();
		UpdateOpen();
	}
}

void ALevelDoor::SetHeldShut(const bool bHeld)
{
	bHeldShut = bHeld;
	UpdateOpen();
}

void ALevelDoor::ApplyHeldOpen()
{
	const int32 Sealed = TileStates::MakeStates({ETileState::Sealed});
	const int32 OfPrefab = GetClass()->GetDefaultObject<ALevelDoor>()->States->SupportedStates;
	States->SupportedStates = bHeldOpen ? OfPrefab & ~Sealed : OfPrefab;
}

bool ALevelDoor::ShouldStayOpen() const
{
	return State == ELevelDoorState::Open || State == ELevelDoorState::RewardRoomWall || bHeldOpen;
}

void ALevelDoor::SetArenaLocked(const bool bLocked)
{
	States->SetFight(bLocked);
}

bool ALevelDoor::IsArenaLocked() const
{
	return States->GetState() == ETileState::Sealed;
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
	Receiver->GetDepletedDelegate().AddUObject(this, &ALevelDoor::BreakThrough);
	AddInstanceComponent(Receiver);
	Receiver->RegisterComponent();
	Refresh();
}

void ALevelDoor::Unseal()
{
	States->SetNeedsPower(false);
}

void ALevelDoor::BreakThrough()
{
	if (bDestructible)
	{
		Unseal();
	}
}

bool ALevelDoor::CanOpen() const
{
	return States->CanUse() && !bHeldShut;
}

ETileState ALevelDoor::GetTileState() const
{
	return States->GetState();
}

bool ALevelDoor::RequestOpen()
{
	if (!bOpen && HasAuthority() && CanOpen())
	{
		SetOpen(true);
	}
	return bOpen;
}

bool ALevelDoor::RequestClose()
{
	const bool bHeld = bHeldOpen && CanOpen();
	if (bOpen && HasAuthority() && !bHeld && !IsDoorwayTaken())
	{
		SetOpen(false);
	}
	return !bOpen;
}

void ALevelDoor::SetOpen(const bool bNowOpen)
{
	bOpen = bNowOpen;
	Refresh();
}

void ALevelDoor::ApplyRules()
{
	if (!CanOpen())
	{
		RequestClose();
	}
	else if (bHeldOpen)
	{
		RequestOpen();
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
	ApplyRules();
	if (CanOpen() && (ShouldStayOpen() || IsPawnNear()))
	{
		RequestOpen();
	}
	else
	{
		RequestClose();
	}
}

bool ALevelDoor::IsPawnNear() const
{
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (IsNear(**It))
		{
			return true;
		}
	}
	return false;
}

bool ALevelDoor::IsNear(const AActor& Actor) const
{
	return LevelPawnZone::Contains(*Approach, Actor);
}

bool ALevelDoor::IsDoorwayTaken() const
{
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (LevelPawnZone::Touches(*Doorway, **It))
		{
			return true;
		}
	}
	return false;
}

void ALevelDoor::OnRep_Door()
{
	ApplyHeldOpen();
	Refresh();
}

void ALevelDoor::Refresh()
{
	UpdateVisuals();
	if (HasActorBegunPlay())
	{
		NotifyBlueprint(false);
	}
}

void ALevelDoor::NotifyBlueprint(const bool bInstant)
{
	// Told values are written before each event: a graph may command the door from inside it.
	const ETileState NewState = GetTileState();
	if (bInstant || ToldState != NewState)
	{
		ToldState = NewState;
		OnTileStateChanged(NewState, bInstant);
	}
	if (bDestructible && !bToldDestructible)
	{
		bToldDestructible = true;
		OnBecameDestructible();
	}
	if (bInstant || bToldOpen != bOpen)
	{
		bToldOpen = bOpen;
		OnOpenChanged(bOpen, bInstant);
	}
}

void ALevelDoor::OnOpenChanged_Implementation(bool bNowOpen, bool bInstant)
{
}

void ALevelDoor::OnTileStateChanged_Implementation(ETileState NewState, bool bInstant)
{
}

void ALevelDoor::OnBecameDestructible_Implementation()
{
}

void ALevelDoor::UpdateVisuals()
{
	const ETileState Now = States->GetState();
	const bool bBroken = Now == ETileState::Broken;
	const bool bPanel = !bBroken && !bOpen;
	Panel->SetVisibility(bPanel);
	Panel->SetCollisionEnabled(bPanel ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	const TSoftObjectPtr<UMaterialInterface>& Material = State == ELevelDoorState::RewardRoomWall && !bDestructible ? RewardRoomWallMaterial : Now != ETileState::Ready ? LockedMaterial : ClosedMaterial;
	Panel->SetMaterial(0, Material.LoadSynchronous());
	for (UStaticMeshComponent* Bar : Bars)
	{
		Bar->SetVisibility(bBroken);
		Bar->SetCollisionEnabled(bBroken ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		Bar->SetMaterial(0, LockedMaterial.LoadSynchronous());
	}
	const EStateIndicator Indicator = StateIndicatorMapping::ForDoor(Now, ShouldStayOpen());
	FrontLamps->SetState(Indicator);
	BackLamps->SetState(Indicator);
}
