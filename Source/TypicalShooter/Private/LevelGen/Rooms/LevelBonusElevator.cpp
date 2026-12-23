#include "LevelGen/Rooms/LevelBonusElevator.h"

#include "ItemsContainer.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/States/LevelStateSettings.h"
#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"

ALevelBonusElevator::ALevelBonusElevator()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	// Replicated as a link of the power chain (the door's lamps show its puzzle); the logic stays on the server.
	bReplicates = true;
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	States->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
	BossPower = CreateDefaultSubobject<ULevelStateComponent>(TEXT("BossPower"));
}

void ALevelBonusElevator::LinkPower()
{
	if (IsValid(Door))
	{
		// What powers the elevator points its laser at the door (TileStates R36).
		States->LinkOffset = GetActorTransform().InverseTransformPosition(Door->GetStates()->GetLinkPoint());
		Door->GetStates()->AddSource(States);
		Door->SetHeldShut(true);
	}
	if (IsValid(Exit))
	{
		Exit->GetStates()->AddSource(BossPower);
	}
}

void ALevelBonusElevator::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	SetActorTickInterval(ULevelGenSettings::Get().PlayerCheckInterval);
	States->LinkOffset = ULevelStateSettings::Get().GetLinkOffset();
	BossPower->LinkOffset = States->LinkOffset;
}

void ALevelBonusElevator::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		LinkPower();
		States->SetNeedsPower(true);
		States->GetStateChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent* Changed)
		{
			if (Changed->CanUse())
			{
				CallCab();
			}
		});
	}
	if (!HasAuthority() || !IsValid(Arena))
	{
		return;
	}
	Arena->GetFightStartedDelegate().AddUObject(this, &ALevelBonusElevator::OnArenaFightStarted);
	Arena->GetFightOverDelegate().AddUObject(this, &ALevelBonusElevator::OnArenaFightOver);
}

void ALevelBonusElevator::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	CallFight();
}

void ALevelBonusElevator::CallCab()
{
	if (bCabCalled)
	{
		return;
	}
	bCabCalled = true;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: powered, the cab brings the boss"), *GetName());
	if (!IsValid(Cab))
	{
		OnCabArrived();
		return;
	}
	Cab->StartRide(Cab->GetRideOffset(), 0.f);
	FTimerHandle Timer;
	GetWorldTimerManager().SetTimer(Timer, this, &ALevelBonusElevator::OnCabArrived, Cab->GetRideDuration());
}

void ALevelBonusElevator::OnCabArrived()
{
	States->SetPowering(true);
	SetActorTickEnabled(true);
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

bool ALevelBonusElevator::IsPlayerAtDoor() const
{
	return Arena->GetPlayers().ContainsByPredicate([this](const APawn* Player)
	{
		return Arena->IsInside(*Player) && (!IsValid(Door) || Door->IsNear(*Player));
	});
}

void ALevelBonusElevator::CallFight()
{
	if (bFightCalled || !IsValid(Arena) || !Arena->CanStartFight() || !IsPlayerAtDoor())
	{
		return;
	}
	bFightCalled = true;
	SetActorTickEnabled(false);
	const FVector CabFloor = IsValid(Cab) ? Cab->GetActorLocation() : GetActorLocation();
	Arena->StartFightWithAll(GetFightWaves(), &CabFloor);
}

void ALevelBonusElevator::OnArenaFightStarted(ALevelArena* Started)
{
	if (!bFightCalled || bBossOut)
	{
		return;
	}
	bBossOut = true;
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: the boss steps out of the cab"), *GetName());
	if (IsValid(Door))
	{
		Door->SetHeldShut(false);
		Door->SetHeldOpen(true);
	}
}

void ALevelBonusElevator::OnArenaFightOver(ALevelArena* Over)
{
	if (IsFightingBoss())
	{
		OnBossBeaten();
	}
}

void ALevelBonusElevator::OnBossBeaten()
{
	if (IsValid(Door))
	{
		Door->SetHeldOpen(false);
	}
	if (IsValid(Exit))
	{
		RewardContainer = Exit->GiveReward({LootTable, LootLevel, Reward.Quality, Reward.Seed, ULevelGenSettings::Get().BossRewardName});
	}
	BossPower->SetPowering(true);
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
