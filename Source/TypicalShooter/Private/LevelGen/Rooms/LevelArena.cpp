#include "LevelGen/Rooms/LevelArena.h"

#include "Algo/Transform.h"
#include "Enemies/EnemyCharacter.h"
#include "ItemsContainer.h"
#include "LevelGen/KeyCardLanding.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/States/LevelStateSettings.h"
#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

ALevelArena::ALevelArena()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	ClearedPower = CreateDefaultSubobject<ULevelStateComponent>(TEXT("ClearedPower"));
}

void ALevelArena::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	SetActorTickInterval(ULevelGenSettings::Get().PlayerCheckInterval);
	ClearedPower->LinkOffset = ULevelStateSettings::Get().GetLinkOffset();
}

void ALevelArena::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority())
	{
		return;
	}
	LinkRewards();
	if (bOnlyFollowUps)
	{
		State = ELevelArenaState::Cleared;
		ClearedPower->SetPowering(true);
	}
}

void ALevelArena::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	if (State == ELevelArenaState::Gathering)
	{
		UpdateGathering();
	}
	else if (State == ELevelArenaState::Idle && IsPlayerInside())
	{
		StartFightWithAll(Waves);
	}
}

TArray<FLevelCell> ALevelArena::GetSpawnCells() const
{
	return Cells.FilterByPredicate([this](const FLevelCell& Cell) { return !RampCells.Contains(Cell); });
}

FKeyCardArena ALevelArena::GetCardFloor() const
{
	FKeyCardArena Floor;
	Floor.Cells = TSet<FLevelCell>(GetSpawnCells());
	Floor.Geometry = Geometry;
	Algo::Transform(SpawnPoints, Floor.SpawnPoints, &FTransform::GetLocation);
	return Floor;
}

bool ALevelArena::StartFight(const TArray<FEnemyWave>& InWaves)
{
	if (!CanStartFight())
	{
		return false;
	}
	BeginFight(InWaves);
	return true;
}

void ALevelArena::BeginFight(const TArray<FEnemyWave>& InWaves)
{
	State = ELevelArenaState::Fighting;
	SetSealed(true);
	FightStarted.Broadcast(this);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: fight %d starts (%d waves)"), *GetName(), FightsOver + 1, InWaves.Num());
	if (!AEnemyWaveSpawner::AreWavesEnabled())
	{
		FinishFight();
		return;
	}
	if (SpawnPoints.IsEmpty())
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("%s: no spawn points, the fight is skipped (LevelGenerationRules B6)"), *GetName());
		FinishFight();
		return;
	}
	const FTransform Transform(GetActorLocation());
	Spawner = GetWorld()->SpawnActorDeferred<AEnemyWaveSpawner>(AEnemyWaveSpawner::StaticClass(), Transform, this);
	Spawner->Waves = InWaves;
	Spawner->bLoopWaves = false;
	Spawner->FirstWaveDelay = FirstWaveDelay;
	Spawner->WaveDelay = WaveDelay;
	Spawner->SpawnRadius = Geometry.TileSize * ULevelGenSettings::Get().SpawnSpread;
	Spawner->EnemyLevel = EnemyLevel;
	Spawner->GiveCompanions(MoveTemp(Companions));
	for (const FTransform& Point : SpawnPoints)
	{
		Spawner->SpawnLocations.Add(Point.GetLocation());
	}
	Spawner->GetAllWavesClearedDelegate().AddUObject(this, &ALevelArena::OnSpawnerCleared);
	Spawner->GetEnemySpawnedDelegate().AddWeakLambda(this, [this](AEnemyCharacter& Enemy) { EnemyCame.Broadcast(Enemy); });
	Spawner->FinishSpawning(Transform);
}

void ALevelArena::OnSpawnerCleared()
{
	// Not inside the spawner's own broadcast: it is destroyed here.
	GetWorldTimerManager().SetTimerForNextTick(this, &ALevelArena::FinishFight);
}

void ALevelArena::FinishFight()
{
	if (IsValid(Spawner))
	{
		Companions.Append(Spawner->TakeCompanions());
		Spawner->Destroy();
	}
	Spawner = nullptr;
	SetSealed(false);
	const bool bFirst = FightsOver == 0 && !bOnlyFollowUps;
	++FightsOver;
	State = ELevelArenaState::Cleared;
	ClearedPower->SetPowering(true);
	if (bFirst)
	{
		for (ALevelDoor* Door : RewardRoomWalls)
		{
			if (IsValid(Door))
			{
				Door->Unseal();
			}
		}
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: fight %d over"), *GetName(), FightsOver);
	FightOver.Broadcast(this);
}

void ALevelArena::SetSealed(const bool bSealed)
{
	for (ALevelDoor* Door : Doors)
	{
		if (IsValid(Door))
		{
			Door->SetArenaLocked(bSealed);
		}
	}
	for (ULevelStateComponent* Object : Objects)
	{
		if (IsValid(Object))
		{
			Object->SetFight(bSealed);
		}
	}
}

void ALevelArena::LinkRewards()
{
	for (const FLevelArenaReward& Reward : Rewards)
	{
		if (Reward.Point)
		{
			Reward.Point->GetStates().AddSource(ClearedPower);
			GiveWhenPowered(Reward);
		}
	}
}

void ALevelArena::GiveWhenPowered(const FLevelArenaReward& Reward)
{
	if (!Reward.Point)
	{
		return;
	}
	ULevelStateComponent& States = Reward.Point->GetStates();
	States.GetStateChangedDelegate().AddWeakLambda(this, [this, Reward](const ULevelStateComponent* Changed)
	{
		if (Changed->CanUse())
		{
			ActivateReward(Reward);
		}
	});
	if (States.CanUse())
	{
		ActivateReward(Reward);
	}
}

AItemsContainer* ALevelArena::ActivateReward(const FLevelArenaReward& Reward)
{
	AItemsContainer* Container = Reward.Activate(LootLevel);
	if (Container)
	{
		RewardContainers.AddUnique(Container);
	}
	return Container;
}

FVector FLevelArenaReward::GetLocation() const
{
	return Point ? Point->GetComponentLocation() : FVector::ZeroVector;
}

AItemsContainer* FLevelArenaReward::Activate(const int32 Level) const
{
	return Point ? Point->ActivateReward({ContainerClass, Level, Quality, Seed}) : nullptr;
}

void ALevelArena::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(Spawner))
	{
		Spawner->Destroy();
	}
	for (const TWeakObjectPtr<AEnemyCharacter>& Companion : Companions)
	{
		if (Companion.IsValid())
		{
			Companion->Destroy();
		}
	}
	for (AItemsContainer* Container : RewardContainers)
	{
		if (IsValid(Container))
		{
			Container->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}
