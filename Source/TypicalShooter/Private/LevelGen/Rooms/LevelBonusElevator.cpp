#include "LevelGen/Rooms/LevelBonusElevator.h"

#include "ItemsContainer.h"
#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"

ALevelBonusElevator::ALevelBonusElevator()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ALevelBonusElevator::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority() || !IsValid(Arena))
	{
		return;
	}
	Arena->GetFightOverDelegate().AddUObject(this, &ALevelBonusElevator::OnArenaFightOver);
	for (ALevelMechanism* Mechanism : Mechanisms)
	{
		if (IsValid(Mechanism))
		{
			Mechanism->GetActiveChangedDelegate().AddWeakLambda(this, [this](ALevelMechanism*) { TryLaunch(); });
		}
	}
}

TArray<FEnemyWave> ALevelBonusElevator::GetFightWaves() const
{
	TArray<FEnemyWave> Waves = ExtraWaves;
	if (BossClass)
	{
		FEnemyWave& Boss = Waves.AddDefaulted_GetRef();
		Boss.Enemies.Add({BossClass, 1});
	}
	return Waves;
}

void ALevelBonusElevator::TryLaunch()
{
	const bool bPowered = !Mechanisms.ContainsByPredicate([](const ALevelMechanism* Mechanism) { return IsValid(Mechanism) && !Mechanism->IsActive(); });
	if (State != ELevelBonusElevatorState::Waiting || !IsValid(Arena) || !Arena->IsCleared() || !bPowered)
	{
		return;
	}
	State = ELevelBonusElevatorState::Launched;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: launched, the boss comes"), *GetName());
	Arena->StartFight(GetFightWaves());
}

void ALevelBonusElevator::OnArenaFightOver(ALevelArena* Over)
{
	if (State == ELevelBonusElevatorState::Launched)
	{
		OpenElevator();
	}
	else
	{
		TryLaunch();
	}
}

void ALevelBonusElevator::OpenElevator()
{
	State = ELevelBonusElevatorState::Open;
	if (IsValid(Door))
	{
		Door->Unseal();
	}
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
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: the boss is dead, the elevator is open"), *GetName());
}

void ALevelBonusElevator::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(RewardContainer))
	{
		RewardContainer->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}
