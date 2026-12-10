#include "Enemies/EnemyCharacter.h"

#include "TS_GAS.h"
#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Tactics/EnemyThreat.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "TypicalShooter.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/DefaultAttackSetup.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShotAim.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"

AEnemyCharacter::AEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UTSCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Block Visibility (the Pawn profile ignores it): aim traces stop on enemies and enemies block each other's line of sight.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	// Crouches behind half cover (enemy tactics R10).
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

	Gas = CreateDefaultSubobject<UTS_GAS>(TEXT("Ability System"));
	Gas->SetIsReplicated(true);
	Gas->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	HealthAttributes = CreateDefaultSubobject<UHealthAttributeSet>(TEXT("Health Attributes"));
	AttackAttributes = CreateDefaultSubobject<UAttackAttributeSet>(TEXT("Attack Attributes"));

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->MaxHealth = 60.f;
	DamageReceiver = CreateDefaultSubobject<UGasDamageReceiverComponent>(TEXT("Damage Receiver"));
	ActionAnims = CreateDefaultSubobject<UCharacterActionAnimComponent>(TEXT("Action Anims"));
	DeathRagdoll = CreateDefaultSubobject<UDeathRagdollComponent>(TEXT("Death Ragdoll"));
	Stagger = CreateDefaultSubobject<UEnemyStaggerComponent>(TEXT("Stagger"));
	Look = CreateDefaultSubobject<UEnemyLookComponent>(TEXT("Look"));
	Look->Look = EnemyLooks::Shooter();

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(GetCapsuleComponent());
	Muzzle->SetRelativeLocation(FVector(50.f, 0.f, 50.f));
	Muzzle->ComponentTags.Add(FShotAim::MuzzleTag);

	HeadWeakSpot = CreateDefaultSubobject<UEnemyWeakSpotComponent>(TEXT("Head Weak Spot"));
	HeadWeakSpot->SetupAttachment(GetCapsuleComponent());
	HeadWeakSpot->SetSphereRadius(16.f);
	HeadWeakSpot->SetRelativeLocation(FVector(0.f, 0.f, GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() - 18.f));

	// Steer around other enemies (RVO): path following ignores pawns, and an ally standing on the path would otherwise
	// stop an enemy on its way to its sector for good.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bUseRVOAvoidance = true;
	Movement->AvoidanceConsiderationRadius = 400.f;
	Movement->AvoidanceWeight = 0.5f;
	Movement->RotationRate = FRotator(0.f, 540.f, 0.f);
	ApplyOrientationMode(EEnemyOrientationMode::OrientToMovement);

	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	AttackAbility = UPrimaryAttackAbility::StaticClass();
	using A = EAttackAttribute;
	AttackStats = {
		{ A::FireEndDistance, 5000.f }, { A::ShotsPerBurst, 3.f }, { A::ShotInterval, 0.15f }, { A::BurstInterval, 1.5f },
		{ A::ProjectileSpeed, 2500.f }, { A::DamagePhysical, 4.f },
		// Some spread, so the enemy level's accuracy curve has something to scale (Run R10).
		{ A::SpreadPerShot, 0.5f }, { A::SpreadMax, 2.f }, { A::SpreadRecovery, 4.f } };
}

void AEnemyCharacter::SetEnemyLevel(const int32 Level)
{
	EnemyLevel = UEnemyLevelSettings::ClampLevel(Level);
}

namespace EnemyCharacterLevel
{
	bool IsDamage(const EAttackAttribute Attribute)
	{
		return Attribute >= EAttackAttribute::DamagePhysical && Attribute < EAttackAttribute::Count;
	}

	/** How an attack attribute grows with the enemy's level (Run R9, R10). */
	float Multiplier(const EAttackAttribute Attribute, const int32 Level)
	{
		const UEnemyLevelSettings* Settings = GetDefault<UEnemyLevelSettings>();
		if (IsDamage(Attribute))
		{
			return Settings->GetDamageMultiplier(Level);
		}
		switch (Attribute)
		{
		case EAttackAttribute::SpreadPerShot:
		case EAttackAttribute::SpreadMax:
			return Settings->GetSpreadMultiplier(Level);
		case EAttackAttribute::BurstInterval:
			return Settings->GetBurstIntervalMultiplier(Level);
		default:
			return 1.f;
		}
	}
}

void AEnemyCharacter::SetHasTarget(const bool bHasTarget)
{
	ApplyOrientationMode(bHasTarget ? CombatOrientation : EEnemyOrientationMode::OrientToMovement);
}

void AEnemyCharacter::ApplyOrientationMode(const EEnemyOrientationMode Mode)
{
	OrientationMode = Mode;
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	// The movement component turns the body at RotationRate in both modes: no snapping to the controller.
	bUseControllerRotationYaw = false;
	Movement->bUseControllerDesiredRotation = Mode == EEnemyOrientationMode::Strafe;
	Movement->bOrientRotationToMovement = Mode == EEnemyOrientationMode::OrientToMovement;
}

UAbilitySystemComponent* AEnemyCharacter::GetAbilitySystemComponent() const
{
	return Gas;
}

void AEnemyCharacter::SetFiring(const bool bFire)
{
	if (bFire == bFiring || bDead || !HasAuthority())
	{
		return;
	}
	bFiring = bFire;
	constexpr int32 InputID = static_cast<int32>(EAttackInputID::PrimaryAttack);
	if (bFire)
	{
		Gas->AbilityLocalInputPressed(InputID);
	}
	else
	{
		Gas->AbilityLocalInputReleased(InputID);
	}
}

void AEnemyCharacter::BeginPlay()
{
	// Before the components' BeginPlay: the health component reads the ASC and MaxHealth there.
	Gas->InitAbilityActorInfo(this, this);
	Health->MaxHealth *= GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(EnemyLevel);
	GetCharacterMovement()->MaxWalkSpeed *= GetDefault<UEnemyLevelSettings>()->GetMoveSpeedMultiplier(EnemyLevel);
	Super::BeginPlay();
	if (HasAuthority())
	{
		GrantAttack();
		Health->GetDepletedDelegate().AddUObject(this, &AEnemyCharacter::Die);
		if (UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>())
		{
			Director->Register(this);
		}
	}
}

void AEnemyCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>())
	{
		Director->Unregister(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool AEnemyCharacter::IsStaggered() const
{
	return Stagger && Stagger->IsStaggered();
}

bool AEnemyCharacter::IsUnderFire() const
{
	const float Window = GetDefault<UEnemyCoordinationSettings>()->Threat.UnderFireTime;
	return Stagger && GetWorld()->GetTimeSeconds() - Stagger->GetLastDamageTime() < Window;
}

bool AEnemyCharacter::IsRetreating() const
{
	const float Fraction = GetDefault<UEnemyCoordinationSettings>()->Threat.RetreatHealthFraction;
	return bCanRetreat && Health && EnemyThreat::IsWounded(Health->GetHealth(), Health->GetMaxHealth(), Fraction);
}

bool AEnemyCharacter::CanShootAt(const AActor* Target) const
{
	if (!Target || bDead)
	{
		return false;
	}
	const FVector From = Muzzle->GetComponentLocation();
	const FVector To = Target->GetActorLocation();
	const float Range = Gas->GetNumericAttribute(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, EAttackAttribute::FireEndDistance));
	if (FVector::DistSquared(From, To) > FMath::Square(Range))
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyLineOfSight), false, this);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params) || Hit.GetActor() == Target;
}

void AEnemyCharacter::UpdateAttack(const AActor* Target, const bool bMayAttack)
{
	SetFiring(bMayAttack && CanAttack(Target));
}

void AEnemyCharacter::StopAttack()
{
	SetFiring(false);
}

void AEnemyCharacter::UpdateFiring(const AActor* Target)
{
	SetFiring(CanShootAt(Target));
}

void AEnemyCharacter::Die()
{
	if (bDead)
	{
		return;
	}
	StopAttack();
	bDead = true;
	Gas->CancelAllAbilities();

	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (AController* OwnController = GetController())
	{
		OwnController->StopMovement();
	}
	DetachFromControllerPendingDestroy();
	SetLifeSpan(DeathLifeSpan);
	if (UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>())
	{
		Director->Unregister(this);
	}

	UE_LOG(LogTypicalShooter, Log, TEXT("Enemy %s died"), *GetName());
	DiedDelegate.Broadcast(this);
	OnDied.Broadcast(this);
}

void AEnemyCharacter::GrantAttack()
{
	for (const FAttackStatBonus& Stat : AttackStats)
	{
		const float Value = Stat.Value * EnemyCharacterLevel::Multiplier(Stat.Attribute, EnemyLevel);
		Gas->SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, Stat.Attribute), Value);
	}
	if (AttackAbility)
	{
		Gas->GiveAbility(FGameplayAbilitySpec(AttackAbility, 1, static_cast<int32>(EAttackInputID::PrimaryAttack), this));
	}
}
