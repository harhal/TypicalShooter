#include "Enemies/EnemyCharacter.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "TS_GAS.h"
#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyBossBarComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Tactics/EnemyThreat.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Misc/DataValidation.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "TypicalShooter.h"
#include "Push/PushableComponent.h"
#include "Push/StunOutlineComponent.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Net/UnrealNetwork.h"
#include "NeoPlasma/PlasmedLookComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShotAim.h"
#include "StateTree.h"
#include "Enemies/EnemyHitBodies.h"
#include "UI/CombatHud/EnemyBarsSubsystem.h"
#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"

AEnemyCharacter::AEnemyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UTSCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Block Visibility (the Pawn profile ignores it): aim traces stop on enemies and enemies block each other's line of sight.
	// With a skinned body its bone colliders do it instead (EnemyHitBodies).
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	// Crouches behind half cover (enemy tactics R10).
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

	Gas = CreateDefaultSubobject<UTS_GAS>(TEXT("Ability System"));
	Gas->SetIsReplicated(true);
	Gas->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);
	HealthAttributes = CreateDefaultSubobject<UHealthAttributeSet>(TEXT("Health Attributes"));
	AttackAttributes = CreateDefaultSubobject<UAttackAttributeSet>(TEXT("Attack Attributes"));

	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	DamageReceiver = CreateDefaultSubobject<UGasDamageReceiverComponent>(TEXT("Damage Receiver"));
	ActionAnims = CreateDefaultSubobject<UCharacterActionAnimComponent>(TEXT("Action Anims"));
	DeathRagdoll = CreateDefaultSubobject<UDeathRagdollComponent>(TEXT("Death Ragdoll"));
	DeathRagdoll->bRagdollOnDeath = false; // each type has its own death
	Death = CreateDefaultSubobject<UEnemyDeathComponent>(TEXT("Death"));
	Materialization = CreateDefaultSubobject<UEnemyMaterializationComponent>(TEXT("Materialization"));
	Abilities = CreateDefaultSubobject<UEnemyAbilitiesComponent>(TEXT("Abilities"));
	Stagger = CreateDefaultSubobject<UEnemyStaggerComponent>(TEXT("Stagger"));
	Pushable = CreateDefaultSubobject<UPushableComponent>(TEXT("Pushable"));
	StunOutline = CreateDefaultSubobject<UStunOutlineComponent>(TEXT("Stun Outline"));
	BodyHits = CreateDefaultSubobject<UEnemyBodyHitsComponent>(TEXT("Body"));
	Look = CreateDefaultSubobject<UEnemyLookComponent>(TEXT("Look"));
	PlasmedLook = CreateDefaultSubobject<UPlasmedLookComponent>(TEXT("Plasmed Look"));

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(GetCapsuleComponent());
	Muzzle->ComponentTags.Add(FShotAim::GetMuzzleTag());

	HeadWeakSpot = CreateOptionalDefaultSubobject<UEnemyWeakSpotComponent>(TEXT("Head Weak Spot"));
	if (HeadWeakSpot)
	{
		HeadWeakSpot->SetupAttachment(GetCapsuleComponent());
	}

	// Steer around other enemies (RVO): path following ignores pawns, and an ally standing on the path would otherwise
	// stop an enemy on its way to its sector for good.
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bUseRVOAvoidance = true;
	ApplyOrientationMode(EEnemyOrientationMode::OrientToMovement);

	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

}

void AEnemyCharacter::SetEnemyLevel(const int32 Level)
{
	EnemyLevel = DifficultyLevel::Clamp(Level);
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
	Movement->bUseControllerDesiredRotation = !bFacingHeld && Mode == EEnemyOrientationMode::Strafe;
	Movement->bOrientRotationToMovement = !bFacingHeld && Mode == EEnemyOrientationMode::OrientToMovement;
}

void AEnemyCharacter::HoldFacing(const bool bHold)
{
	bFacingHeld = bHold;
	ApplyOrientationMode(OrientationMode);
}

UAbilitySystemComponent* AEnemyCharacter::GetAbilitySystemComponent() const
{
	return Gas;
}

void AEnemyCharacter::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Abilities->TickUses(DeltaSeconds);
	}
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

void AEnemyCharacter::AppearInCircle()
{
	Materialization->Appear();
}

void AEnemyCharacter::BeginPlay()
{
	EnemyHitBodies::Apply(*this);
	if (bDead)
	{
		RemoveDeadCollision(); // to who joins later
	}
	// Before the components' BeginPlay: the health component reads the ASC and MaxHealth there.
	Gas->InitAbilityActorInfo(this, this);
	Health->MaxHealth *= GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(EnemyLevel);
	GetCharacterMovement()->MaxWalkSpeed *= GetDefault<UEnemyLevelSettings>()->GetMoveSpeedMultiplier(EnemyLevel);
	Super::BeginPlay();
	if (bDead)
	{
		OnBodyDied();
	}
	if (UEnemyBarsSubsystem* Bars = UWorld::GetSubsystem<UEnemyBarsSubsystem>(GetWorld()); Bars && !FindComponentByClass<UEnemyBossBarComponent>())
	{
		Bars->Track(*this);
	}
	if (HasAuthority())
	{
		GrantAttack();
		Abilities->Grant();
		Pushable->CanBePushed.BindWeakLambda(this, [this] { return !bDead && !IsInvulnerable(); });
		Health->GetDepletedDelegate().AddUObject(this, &AEnemyCharacter::Die);
		UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
		if (Director && bFightsInGroup)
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
	if (UEnemyBarsSubsystem* Bars = UWorld::GetSubsystem<UEnemyBarsSubsystem>(GetWorld()))
	{
		Bars->Forget(*this);
	}
	Super::EndPlay(EndPlayReason);
}

bool AEnemyCharacter::IsStaggered() const
{
	return Stagger && Stagger->IsStaggered();
}

bool AEnemyCharacter::IsInvulnerable() const
{
	return Gas->HasMatchingGameplayTag(EnemyTags::State_Invulnerable);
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

void AEnemyCharacter::StopAttack()
{
	SetFiring(false);
	Abilities->CancelAll();
}

AActor* AEnemyCharacter::ChooseTarget() const
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	return Director ? Director->FindTargetFor(this) : nullptr;
}

bool AEnemyCharacter::CanAttack(const AActor* Target) const
{
	return AttackAbility ? CanShootAt(Target) : Abilities->HasAttackReaching(Target);
}

bool AEnemyCharacter::IsAttackLocked() const
{
	return Abilities->IsStandingStill();
}

void AEnemyCharacter::UpdateFiring(const AActor* Target)
{
	SetFiring(CanShootAt(Target));
}

void AEnemyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyCharacter, bDead);
}

void AEnemyCharacter::OnRep_Dead()
{
	// Before BeginPlay: that does it.
	if (HasActorBegunPlay())
	{
		RemoveDeadCollision();
		OnBodyDied();
	}
}

void AEnemyCharacter::RemoveDeadCollision()
{
	Death->RemoveCollision();
	EnemyHitBodies::Disable(*this);
}

void AEnemyCharacter::Die()
{
	if (bDead)
	{
		return;
	}
	StopAttack();
	bDead = true;
	Abilities->EndAll();
	Gas->CancelAllAbilities();

	// A ragdoll falls by itself.
	const float FallTime = Death->Begin(!GetCharacterMovement()->IsMovingOnGround() && !DeathRagdoll->bRagdollOnDeath);
	RemoveDeadCollision();
	if (AController* OwnController = GetController())
	{
		OwnController->StopMovement();
	}
	DetachFromControllerPendingDestroy();
	if (bBodyStays)
	{
		Death->LeaveRemainsIn(FallTime + DeathLifeSpan);
	}
	else
	{
		SetLifeSpan(FallTime + DeathLifeSpan);
	}
	if (UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>())
	{
		Director->Unregister(this);
	}

	UE_LOG(LogTypicalShooter, Log, TEXT("Enemy %s died"), *GetName());
	OnBodyDied();
	DiedDelegate.Broadcast(this);
	OnDied.Broadcast(this);
}

void AEnemyCharacter::LifeSpanExpired()
{
	if (bDead)
	{
		Death->LeaveRemains();
	}
	Super::LifeSpanExpired();
}

void AEnemyCharacter::GrantAttack()
{
	for (const FAttackStatBonus& Stat : AttackStats)
	{
		const float Value = Stat.Value * GetDefault<UEnemyLevelSettings>()->GetAttackMultiplier(Stat.Attribute, EnemyLevel);
		Gas->SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, Stat.Attribute), Value);
	}
	if (AttackAbility)
	{
		Gas->GiveAbility(FGameplayAbilitySpec(AttackAbility, 1, static_cast<int32>(EAttackInputID::PrimaryAttack), this));
	}
}

#if WITH_EDITOR
EDataValidationResult AEnemyCharacter::IsDataValid(FDataValidationContext& Context) const
{
	if (!Behavior)
	{
		Context.AddError(INVTEXT("The enemy does nothing: Behavior."));
	}
	if (Health->MaxHealth <= 0.f)
	{
		Context.AddError(INVTEXT("The enemy has no health: Health -> Max Health."));
	}
	if (GetCharacterMovement()->MaxWalkSpeed <= 0.f)
	{
		Context.AddError(INVTEXT("The enemy cannot walk: Character Movement -> Max Walk Speed."));
	}
	if (DeathLifeSpan <= 0.f)
	{
		Context.AddError(INVTEXT("Nothing says when the dead body goes away or leaves its remains: Death Life Span."));
	}
	if (Death->Composition == EEnemyComposition::None)
	{
		Context.AddError(INVTEXT("It is not said what the enemy is made of: Death -> Composition."));
	}
	if (Death->Composition == EEnemyComposition::Robot && Death->Scrap <= 0.f)
	{
		Context.AddError(INVTEXT("The robot leaves no scrap: Death -> Scrap."));
	}
	if (AttackAbility && AttackStats.IsEmpty())
	{
		Context.AddError(INVTEXT("The enemy has an attack without numbers: Attack Stats."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
