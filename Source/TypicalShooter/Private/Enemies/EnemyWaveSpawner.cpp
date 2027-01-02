#include "Enemies/EnemyWaveSpawner.h"

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "TypicalShooter.h"
#include "GameLoop/GameLoopRules.h"

namespace EnemyWaveSpawnerCVars
{
	static TAutoConsoleVariable<bool> CVarWavesEnabled(TEXT("TypicalShooter.Enemies.Waves"), true,
		TEXT("Enemy wave spawners start their waves when they begin play (0 = no waves; for tests and debugging)."));
}

bool AEnemyWaveSpawner::AreWavesEnabled()
{
	return EnemyWaveSpawnerCVars::CVarWavesEnabled.GetValueOnGameThread();
}

void AEnemyWaveSpawner::SetWavesEnabled(const bool bEnabled)
{
	EnemyWaveSpawnerCVars::CVarWavesEnabled->Set(bEnabled, ECVF_SetByCode);
}

AEnemyWaveSpawner::AEnemyWaveSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Random.GenerateNewSeed();
}

void AEnemyWaveSpawner::BeginPlay()
{
	Super::BeginPlay();
	if (!AreWavesEnabled())
	{
		UE_LOG(LogTypicalShooter, Log, TEXT("%s: waves disabled (TypicalShooter.Enemies.Waves 0)"), *GetName());
	}
	else if (!GameLoopRules::AllowsEnemyWaves(this))
	{
		UE_LOG(LogTypicalShooter, Log, TEXT("%s: no waves in the lobby"), *GetName());
	}
	else if (HasAuthority() && (Waves.Num() > 0 || !bLoopWaves))
	{
		ScheduleNextWave(FirstWaveDelay);
	}
}

void AEnemyWaveSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		const TArray<TObjectPtr<AEnemyCharacter>> Enemies = MoveTemp(Alive);
		Alive.Reset();
		for (AEnemyCharacter* Enemy : Enemies)
		{
			if (IsValid(Enemy))
			{
				Enemy->OnEndPlay.RemoveDynamic(this, &AEnemyWaveSpawner::OnEnemyEndPlay);
				Enemy->Destroy();
			}
		}
		for (const TWeakObjectPtr<AEnemyCharacter>& Companion : TakeCompanions())
		{
			if (Companion.IsValid())
			{
				Companion->Destroy();
			}
		}
	}
	GetWorldTimerManager().ClearTimer(WaveTimer);
	Super::EndPlay(EndPlayReason);
}

void AEnemyWaveSpawner::ScheduleNextWave(const float Delay)
{
	if (Delay <= 0.f)
	{
		StartNextWave();
		return;
	}
	GetWorldTimerManager().SetTimer(WaveTimer, this, &AEnemyWaveSpawner::StartNextWave, Delay);
}

void AEnemyWaveSpawner::StartNextWave()
{
	if (IsLastWave())
	{
		MarkCleared(); // no waves at all
		return;
	}
	WaveIndex = (WaveIndex + 1) % Waves.Num();
	++WavesStarted;
	for (const FEnemyWaveEntry& Entry : Waves[WaveIndex].Enemies)
	{
		for (int32 Index = 0; Index < Entry.Count; ++Index)
		{
			SpawnEnemy(IsBelowLimit(Entry) ? Entry.EnemyClass : Entry.Substitute);
		}
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: wave %d started, %d enemies"), *GetName(), WaveIndex + 1, Alive.Num());
	OnWaveStarted.Broadcast(WaveIndex);
	if (Alive.IsEmpty())
	{
		OnWaveOver(); // nothing could spawn: do not stall
	}
}

void AEnemyWaveSpawner::OnWaveOver()
{
	if (IsLastWave())
	{
		MarkCleared();
	}
	else
	{
		ScheduleNextWave(WaveDelay);
	}
}

void AEnemyWaveSpawner::MarkCleared()
{
	if (bCleared)
	{
		return;
	}
	bCleared = true;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: all %d waves cleared"), *GetName(), Waves.Num());
	AllWavesCleared.Broadcast();
	OnAllWavesCleared.Broadcast();
}

bool AEnemyWaveSpawner::IsBelowLimit(const FEnemyWaveEntry& Entry) const
{
	if (Entry.MaxAlive <= 0 || !Entry.EnemyClass)
	{
		return true;
	}
	int32 Living = 0;
	const auto Count = [&Living, &Entry](const AEnemyCharacter* Enemy)
	{
		Living += IsValid(Enemy) && Enemy->IsA(Entry.EnemyClass) && !Enemy->IsDead() ? 1 : 0;
	};
	if (Entry.bLimitOnWholeLevel)
	{
		for (TActorIterator<AEnemyCharacter> It(GetWorld(), Entry.EnemyClass); It; ++It)
		{
			Count(*It);
		}
		return Living < Entry.MaxAlive;
	}
	for (const AEnemyCharacter* Enemy : Alive)
	{
		Count(Enemy);
	}
	for (const TWeakObjectPtr<AEnemyCharacter>& Companion : Companions)
	{
		Count(Companion.Get());
	}
	return Living < Entry.MaxAlive;
}

void AEnemyWaveSpawner::SpawnEnemy(const TSubclassOf<AEnemyCharacter> EnemyClass)
{
	if (!EnemyClass)
	{
		return;
	}
	const FVector Location = PickSpawnLocation(*EnemyClass.GetDefaultObject()->GetCapsuleComponent());
	const FRotator Rotation(0.f, 360.f * Random.FRand(), 0.f);

	// Deferred: the level must be set before the enemy's BeginPlay.
	const FTransform Transform(Rotation, Location);
	AEnemyCharacter* Enemy = GetWorld()->SpawnActorDeferred<AEnemyCharacter>(EnemyClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Enemy)
	{
		Enemy->SetEnemyLevel(EnemyLevel);
		Enemy->GetMaterialization()->Appear();
		Enemy->FinishSpawning(Transform);
	}
	Track(Enemy);
}

void AEnemyWaveSpawner::Track(AEnemyCharacter* Enemy)
{
	if (Enemy && !Enemy->bFightsInGroup)
	{
		Companions.AddUnique(Enemy);
	}
	else if (Enemy && !Enemy->IsDead() && !Alive.Contains(Enemy))
	{
		Alive.Add(Enemy);
		Enemy->GetDiedDelegate().AddUObject(this, &AEnemyWaveSpawner::OnEnemyGone);
		Enemy->OnEndPlay.AddDynamic(this, &AEnemyWaveSpawner::OnEnemyEndPlay);
		// Its minions belong to the wave as well: the wave is over when they are dead too (enemy tactics R18).
		Enemy->GetSummonedDelegate().AddUObject(this, &AEnemyWaveSpawner::OnEnemySummoned);
	}
}

void AEnemyWaveSpawner::OnEnemySummoned(AEnemyCharacter* Summoner, AEnemyCharacter* Minion)
{
	Track(Minion);
}

FVector AEnemyWaveSpawner::PickSpawnLocation(const UCapsuleComponent& Capsule)
{
	const FEnemyPlacementSettings& Placement = GetDefault<UEnemyCoordinationSettings>()->Placement;
	const FVector Lift(0.f, 0.f, Capsule.GetScaledCapsuleHalfHeight() + Placement.SpawnLift);
	for (int32 Tries = 0; Tries < SpawnPoints.Num(); ++Tries)
	{
		const AActor* Point = SpawnPoints[NextSpawnPoint++ % SpawnPoints.Num()];
		if (Point)
		{
			return Point->GetActorLocation() + Lift;
		}
	}
	// A random point in the circle where the capsule fits: the circle may reach into level geometry, and an enemy born
	// deep inside a wall stays stuck there. Not on top of another pawn either: the engine would push the enemy aside, out
	// of the circle. In a crowd any point off the geometry will do; else the last try (spawning adjusts it if it can).
	const FVector Center = SpawnLocations.IsEmpty() ? GetActorLocation() : SpawnLocations[NextSpawnLocation++ % SpawnLocations.Num()];
	FVector Location = Center + Lift;
	TOptional<FVector> Crowded;
	for (int32 Try = 0; Try < Placement.SpawnTries; ++Try)
	{
		const FVector2D Offset = FVector2D(Random.GetUnitVector()).GetSafeNormal() * SpawnRadius * FMath::Sqrt(Random.FRand());
		Location = Center + FVector(Offset, 0.f) + Lift;
		if (HasRoomFor(Capsule, Location, true))
		{
			return Location;
		}
		if (!Crowded.IsSet() && HasRoomFor(Capsule, Location, false))
		{
			Crowded = Location;
		}
	}
	return Crowded.Get(Location);
}

bool AEnemyWaveSpawner::HasRoomFor(const UCapsuleComponent& Capsule, const FVector& Location, const bool bAvoidPawns) const
{
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	if (bAvoidPawns)
	{
		Objects.AddObjectTypesToQuery(ECC_Pawn);
	}
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule.GetScaledCapsuleRadius(), Capsule.GetScaledCapsuleHalfHeight());
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemySpawnRoom), false, this);
	return !GetWorld()->OverlapAnyTestByObjectType(Location, FQuat::Identity, Objects, Shape, Params);
}

void AEnemyWaveSpawner::OnEnemyEndPlay(AActor* Actor, const EEndPlayReason::Type Reason)
{
	OnEnemyGone(Cast<AEnemyCharacter>(Actor));
}

void AEnemyWaveSpawner::OnEnemyGone(AEnemyCharacter* Enemy)
{
	if (Alive.Remove(Enemy) > 0 && Alive.IsEmpty() && HasActorBegunPlay())
	{
		OnWaveOver();
	}
}
