#include "Enemies/Types/EnemyLunger.h"

#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Shooting/AttackGameplayAbility.h"

AEnemyLunger::AEnemyLunger()
{
	GetLook()->bTintBodyMesh = false; // the mesh keeps its own palette texture
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	CombatOrientation = EEnemyOrientationMode::OrientToMovement; // on four legs it runs where it goes
	AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank};
}

void AEnemyLunger::SetMeleeState(const EEnemyMeleeState State, const float Duration)
{
	MeleeState = State;
	MeleeStateDuration = Duration;
}

void AEnemyLunger::ArriveSummoned()
{
	if (ArriveTime > 0.f)
	{
		SetMeleeState(EEnemyMeleeState::Arrive, ArriveTime);
		ArrivedAt = GetWorld()->GetTimeSeconds() + ArriveTime;
	}
}

bool AEnemyLunger::IsAttackLocked() const
{
	return MeleeState == EEnemyMeleeState::Arrive || Super::IsAttackLocked();
}

void AEnemyLunger::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && MeleeState == EEnemyMeleeState::Arrive && GetWorld()->GetTimeSeconds() >= ArrivedAt)
	{
		SetMeleeState(EEnemyMeleeState::Idle, 0.f);
	}
}

void AEnemyLunger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyLunger, MeleeState);
	DOREPLIFETIME(AEnemyLunger, MeleeStateDuration);
}
