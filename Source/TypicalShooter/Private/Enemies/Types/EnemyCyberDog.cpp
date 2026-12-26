#include "Enemies/Types/EnemyCyberDog.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyCyberDog::AEnemyCyberDog()
{
	GetLook()->bTintBodyMesh = false; // the mesh keeps its own palette texture
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	CombatOrientation = EEnemyOrientationMode::OrientToMovement; // a dog runs where it goes
	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
}

void AEnemyCyberDog::SetMeleeState(const EEnemyMeleeState State, const float Duration)
{
	MeleeState = State;
	MeleeStateDuration = Duration;
}

void AEnemyCyberDog::ArriveSummoned()
{
	if (ArriveTime > 0.f)
	{
		SetMeleeState(EEnemyMeleeState::Arrive, ArriveTime);
		ArrivedAt = GetWorld()->GetTimeSeconds() + ArriveTime;
	}
}

bool AEnemyCyberDog::IsAttackLocked() const
{
	return MeleeState == EEnemyMeleeState::Arrive || Super::IsAttackLocked();
}

void AEnemyCyberDog::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && MeleeState == EEnemyMeleeState::Arrive && GetWorld()->GetTimeSeconds() >= ArrivedAt)
	{
		SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	}
}

void AEnemyCyberDog::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetDiedDelegate().AddWeakLambda(this, [this](AEnemyCharacter*)
		{
			bDying = true;
			ForceNetUpdate();
			OnBodyDied();
		});
	}
}

void AEnemyCyberDog::OnRep_Dying()
{
	if (bDying)
	{
		OnBodyDied();
	}
}

void AEnemyCyberDog::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCyberDog, MeleeState);
	DOREPLIFETIME(AEnemyCyberDog, MeleeStateDuration);
	DOREPLIFETIME(AEnemyCyberDog, bDying);
}
