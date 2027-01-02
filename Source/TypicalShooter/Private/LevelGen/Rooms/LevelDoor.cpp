#include "LevelGen/Rooms/LevelDoor.h"

#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelPawnZone.h"
#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"
#include "NavAreas/NavArea_Null.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"

ALevelDoor::ALevelDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	// Without it the wall around it would be open for a client far away.
	bAlwaysRelevant = true;
	TileRole = ELevelTileRole::Door;
	Frame = CreateDefaultSubobject<USceneComponent>(TEXT("Frame"));
	Frame->SetupAttachment(RootComponent);
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
	Doorway = CreateDefaultSubobject<UBoxComponent>(TEXT("Doorway"));
	Doorway->SetupAttachment(RootComponent);
	LevelPawnZone::SetUp(*Doorway);
	Doorway->bDynamicObstacle = true;
	Doorway->SetAreaClassOverride(UNavArea_Null::StaticClass());
	Approach = CreateDefaultSubobject<USphereComponent>(TEXT("Approach"));
	Approach->SetupAttachment(RootComponent);
	LevelPawnZone::SetUp(*Approach);
}

void ALevelDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelDoor, Theme);
	DOREPLIFETIME(ALevelDoor, Style);
	DOREPLIFETIME(ALevelDoor, State);
	DOREPLIFETIME(ALevelDoor, bOpen);
	DOREPLIFETIME(ALevelDoor, bDestructible);
}

void ALevelDoor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLamps();
}

void ALevelDoor::BeginPlay()
{
	Super::BeginPlay();
	LevelObjectLamps::FollowSources(*this, *States);
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](ULevelStateComponent*)
	{
		Refresh();
		ApplyRules();
	});
	ApplyRules();
	UpdateLamps();
	UpdateNavmesh();
	NotifyBlueprint(true);
	bAppeared = true;
}

TArray<UStateIndicatorComponent*> ALevelDoor::GetIndicators() const
{
	return LevelObjectLamps::GetStateRows(*this);
}

TArray<ULevelPowerLampsComponent*> ALevelDoor::GetPowerLamps() const
{
	return LevelObjectLamps::GetPowerRows(*this);
}

void ALevelDoor::SetState(const ELevelDoorState InState)
{
	State = InState;
	States->SetBroken(State == ELevelDoorState::Broken);
	States->SetNeedsPower(State == ELevelDoorState::Mechanism || State == ELevelDoorState::RewardRoomWall);
	bOpen = State == ELevelDoorState::Open;
	UpdateLamps();
}

void ALevelDoor::SetLook(const ULevelTheme* InTheme, const ULevelRoomStyle* InStyle)
{
	Theme = InTheme;
	Style = InStyle;
	OnRep_Look();
}

void ALevelDoor::OnRep_Look()
{
	FLevelPieceSpawner::ApplyLook(*this, TileRole, Theme, Style);
	FLevelPieceSpawner::ApplyLamps(*this, Theme);
}

bool ALevelDoor::ShouldStayOpen() const
{
	return State == ELevelDoorState::Open || State == ELevelDoorState::RewardRoomWall;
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
	USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(this);
	Receiver->MaxDurability = DestructibleDurability;
	Receiver->IgnoreHitsOn(*Frame);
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
	return States->CanUse();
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
	if (bOpen && HasAuthority() && !IsDoorwayTaken())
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
	if (HasAuthority() && !CanOpen())
	{
		RequestClose();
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
	Refresh();
}

void ALevelDoor::Refresh()
{
	UpdateLamps();
	UpdateNavmesh();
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

void ALevelDoor::UpdateNavmesh()
{
	Doorway->SetCanEverAffectNavigation(!CanOpen());
}

void ALevelDoor::UpdateLamps()
{
	LevelObjectLamps::ShowState(*this, StateIndicatorMapping::ForDoor(States->GetState(), ShouldStayOpen()));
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
