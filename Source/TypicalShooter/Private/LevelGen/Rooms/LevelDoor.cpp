#include "LevelGen/Rooms/LevelDoor.h"

#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "LevelGen/Rooms/LevelPawnZone.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"

ALevelDoor::ALevelDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
	Doorway = CreateDefaultSubobject<UBoxComponent>(TEXT("Doorway"));
	Doorway->SetupAttachment(RootComponent);
	LevelPawnZone::SetUp(*Doorway);
	Approach = CreateDefaultSubobject<USphereComponent>(TEXT("Approach"));
	Approach->SetupAttachment(RootComponent);
	LevelPawnZone::SetUp(*Approach);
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
	UpdateLamps();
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
		ApplyRules();
	});
	ApplyRules();
	UpdateLamps();
	NotifyBlueprint(true);
	bAppeared = true;
}

TArray<UStateIndicatorComponent*> ALevelDoor::GetIndicators() const
{
	TArray<UStateIndicatorComponent*> Rows;
	GetComponents(Rows);
	Rows.RemoveAll([](const UStateIndicatorComponent* Row) { return Row->IsA<ULevelPowerLampsComponent>(); });
	return Rows;
}

TArray<ULevelPowerLampsComponent*> ALevelDoor::GetPowerLamps() const
{
	TArray<ULevelPowerLampsComponent*> Lamps;
	GetComponents(Lamps);
	return Lamps;
}

void ALevelDoor::SetState(const ELevelDoorState InState)
{
	State = InState;
	States->SetBroken(State == ELevelDoorState::Broken);
	States->SetNeedsPower(State == ELevelDoorState::Mechanism || State == ELevelDoorState::RewardRoomWall || State == ELevelDoorState::Elevator);
	bOpen = State == ELevelDoorState::Open;
	UpdateLamps();
}

void ALevelDoor::SetHeldOpen(const bool bHeld)
{
	if (bHeldOpen != bHeld)
	{
		bHeldOpen = bHeld;
		ApplyHeldOpen();
		Refresh();
		ApplyRules();
	}
}

void ALevelDoor::SetHeldShut(const bool bHeld)
{
	bHeldShut = bHeld;
	ApplyRules();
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
	if (!HasAuthority())
	{
		return;
	}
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
	ApplyRules();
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
	UpdateLamps();
	if (bAppeared)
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

void ALevelDoor::UpdateLamps()
{
	const EStateIndicator Indicator = StateIndicatorMapping::ForDoor(States->GetState(), ShouldStayOpen());
	for (UStateIndicatorComponent* Row : GetIndicators())
	{
		Row->SetState(Indicator);
	}
}

#if WITH_EDITOR
EDataValidationResult ALevelDoor::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (DestructibleDurability <= 0.f)
	{
		Context.AddError(INVTEXT("A door needs the durability of a destructible wall (DestructibleDurability)."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
