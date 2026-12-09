#include "LevelGen/Rooms/LevelBonusElevator.h"

#include "EngineUtils.h"
#include "ItemsContainer.h"
#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "Net/UnrealNetwork.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "StateIndicators/StateIndicatorMapping.h"

ALevelBonusElevator::ALevelBonusElevator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickInterval = SenseInterval;
	// Replicated for its lamp row (StateIndicators R6); the logic stays on the server.
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Lamps = CreateDefaultSubobject<UStateIndicatorComponent>(TEXT("Lamps"));
	Lamps->SetupAttachment(RootComponent);
	Lamps->SetRelativeLocation(FVector(0.f, 0.f, LampHeight));
}

void ALevelBonusElevator::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelBonusElevator, State);
}

void ALevelBonusElevator::SetState(const ELevelBonusElevatorState InState)
{
	State = InState;
	OnRep_State();
}

void ALevelBonusElevator::OnRep_State()
{
	Lamps->SetState(StateIndicatorMapping::ForBonusElevator(State));
}

void ALevelBonusElevator::FaceDoor()
{
	if (IsValid(Door))
	{
		const FVector ToDoor = Door->GetActorLocation() - GetActorLocation();
		SetActorRotation(FRotator(0.f, ToDoor.Rotation().Yaw, 0.f));
	}
}

void ALevelBonusElevator::BeginPlay()
{
	Super::BeginPlay();
	OnRep_State();
	if (HasAuthority())
	{
		FaceDoor();
	}
	if (!HasAuthority() || !IsValid(Arena))
	{
		return;
	}
	Arena->GetFightOverDelegate().AddUObject(this, &ALevelBonusElevator::OnArenaFightOver);
}

void ALevelBonusElevator::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (State == ELevelBonusElevatorState::Ready && IsPlayerInside())
	{
		Launch();
	}
}

bool ALevelBonusElevator::IsPlayerInside() const
{
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (!It->IsA<AEnemyCharacter>() && Geometry.FindCell(It->GetActorLocation()) == Cell)
		{
			return true;
		}
	}
	return false;
}

void ALevelBonusElevator::Unlock()
{
	if (State != ELevelBonusElevatorState::Waiting)
	{
		return;
	}
	SetState(ELevelBonusElevatorState::Ready);
	if (IsValid(Door))
	{
		Door->Unseal();
	}
	SetActorTickEnabled(true);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: unlocked, waits for a player"), *GetName());
}

TArray<FEnemyWave> ALevelBonusElevator::GetFightWaves() const
{
	TArray<FEnemyWave> Waves;
	if (BossClass)
	{
		FEnemyWave& Boss = Waves.AddDefaulted_GetRef();
		Boss.Enemies.Add({BossClass, 1});
	}
	return Waves;
}

void ALevelBonusElevator::Launch()
{
	if (!IsValid(Arena) || Arena->IsFighting())
	{
		return;
	}
	SetState(ELevelBonusElevatorState::Launched);
	SetActorTickEnabled(false);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: descends, the boss comes"), *GetName());
	Arena->StartFight(GetFightWaves());
}

void ALevelBonusElevator::OnArenaFightOver(ALevelArena* Over)
{
	if (State == ELevelBonusElevatorState::Launched)
	{
		OpenElevator();
	}
}

void ALevelBonusElevator::OpenElevator()
{
	SetState(ELevelBonusElevatorState::Open);
	if (IsValid(Exit))
	{
		Exit->Open();
	}
	const FTransform Transform(Reward.Location);
	UClass* Class = ContainerClass ? ContainerClass.Get() : AItemsContainer::StaticClass();
	RewardContainer = GetWorld()->SpawnActorDeferred<AItemsContainer>(Class, Transform, this);
	RewardContainer->LootTable = LootTable;
	RewardContainer->LootLevel = LootLevel;
	RewardContainer->LootSeed = Reward.Seed;
	RewardContainer->LootRarity = Reward.Quality;
	RewardContainer->DisplayName = NSLOCTEXT("TypicalShooter", "LevelBonusElevatorReward", "Boss reward");
	RewardContainer->FinishSpawning(Transform);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: the boss is dead, the elevator leads on"), *GetName());
}

void ALevelBonusElevator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(RewardContainer))
	{
		RewardContainer->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
