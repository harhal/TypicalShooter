// Enemy shooter: GAS health and the same projectile attack as the player (primary slot), with its own weaker base
// stats. The AI decides where to stand and when to fire (SetFiring).

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Enemies/Coordination/EnemyRole.h"
#include "Enemies/Coordination/EnemyRoleStand.h"
#include "Shooting/ShotModifier.h"
#include "Enemies/Cover/EnemyCoverUse.h"
#include "EnemyCharacter.generated.h"

class UAttackAttributeSet;
class UCharacterActionAnimComponent;
class UDeathRagdollComponent;
class UEnemyAbilitiesComponent;
class UEnemyDeathComponent;
class UEnemyMaterializationComponent;
class UStateTree;
class UEnemyBodyHitsComponent;
class UEnemyStaggerComponent;
class UAttackGameplayAbility;
class UGasDamageReceiverComponent;
class UHealthAttributeSet;
class UHealthComponent;
class UPlasmedLookComponent;
class UPushableComponent;
class UStunOutlineComponent;
class AEnemyCharacter;

/** How an enemy turns while moving (locomotion R14). */
UENUM(BlueprintType)
enum class EEnemyOrientationMode : uint8
{
	/** Faces the controller's focus (the target) and moves sideways / backwards: directional animations. */
	Strafe,
	/** Turns towards where it moves. */
	OrientToMovement,
};

DECLARE_MULTICAST_DELEGATE_OneParam(FEnemyDiedNative, AEnemyCharacter*);
DECLARE_MULTICAST_DELEGATE_TwoParams(FEnemySummonedNative, AEnemyCharacter* /*Summoner*/, AEnemyCharacter* /*Minion*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyDiedDynamic, AEnemyCharacter*, Enemy);

UCLASS()
class TYPICALSHOOTER_API AEnemyCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	/** Uses UTSCharacterMovementComponent (locomotion). */
	AEnemyCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** Its behaviour tree (AI component schema), run by its AI controller (enemy behaviour trees R1). None: it does nothing. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	TObjectPtr<UStateTree> Behavior;

	/** Attack ability granted on the server (primary slot). */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack")
	TSubclassOf<UAttackGameplayAbility> AttackAbility;

	/** Base values of the primary attack attributes (the rest stay neutral). */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy|Attack")
	TArray<FAttackStatBonus> AttackStats;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;

	/** Before BeginPlay (deferred spawn): health, damage and behaviour grow with it (Run R8-R10). Clamped to 1-100. */
	void SetEnemyLevel(int32 Level);

	UFUNCTION(BlueprintPure, Category = "Enemy")
	int32 GetEnemyLevel() const { return EnemyLevel; }

	UHealthComponent* GetHealth() const { return Health; }

	/** Server: one of this enemy's weak spots took a hit at Location (enemy tactics R25). Types react to their core
	 *  (the drone detonates...); none by default. */
	virtual void ReactToWeakSpotHit(const class UEnemyWeakSpotComponent& Spot, const FVector& Location) {}

	/** Server: hold / release the attack button. While held, the attack repeats bursts. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	void SetFiring(bool bFire);

	UFUNCTION(BlueprintPure, Category = "Enemy|Attack")
	bool IsFiring() const { return bFiring; }

	/** Target within the attack's fire end distance and a Visibility trace from the muzzle reaches it unblocked. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Attack")
	bool CanShootAt(const AActor* Target) const;

	/**
	 * Could this enemy's attack reach Target right now (the coordinator hands attack tokens only to such enemies)? A shooter
	 * checks CanShootAt, others ask their attack abilities.
	 */
	bool CanAttack(const AActor* Target) const;

	/** Whom it is after now: the director's choice, the nearest living player, unless a type chooses for itself. */
	virtual AActor* ChooseTarget() const;

	/** Server: there is no way to the target it chose; a type that chooses for itself may look for another one. */
	virtual void SkipTarget(const AActor& Unreachable) {}

	/** One of the group that fights the player: it has a role and waits for the attack token, a buffer may link it, a wave
	 *  is over only with its death. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Coordination")
	bool bFightsInGroup = true;

	/** Roles the coordinator may give this enemy; empty = any. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Coordination")
	TArray<EEnemyRole> AllowedRoles = {EEnemyRole::Pressure, EEnemyRole::Flank, EEnemyRole::Cover};

	/** Distance bands of this enemy class per role; roles without an entry use the project's bands. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Coordination")
	TMap<EEnemyRole, FEnemyDistanceBand> RoleBandOverrides;

	/** EnemyRoles::Mask bits of AllowedRoles (0 = any). */
	uint8 GetAllowedRoleMask() const;

	/** Band for Role: this class's override, else UEnemyCoordinationSettings::RoleBands. */
	FEnemyDistanceBand GetRoleBand(EEnemyRole ForRole) const;

	/** Server: drop the attack in progress (combat left, staggered, dead): releases the trigger, cancels the abilities. */
	void StopAttack();

	/** The attack holds the body (a wind-up, a lunge, the pause after it): the AI does not move this enemy meanwhile. */
	virtual bool IsAttackLocked() const;

	/** What it can do besides shooting (enemy behaviour trees R4). */
	UEnemyAbilitiesComponent* GetAbilities() const { return Abilities; }

	/** Null for a type whose head is armoured. */
	class UEnemyWeakSpotComponent* GetHeadWeakSpot() const { return HeadWeakSpot; }

	/** Server, before FinishSpawning: it comes into a fight through the materialization circle. */
	virtual void AppearInCircle();

	/** Server: a summoner just brought it into play; a type may show how it arrives. */
	virtual void ArriveSummoned() {}

	/** Server: it came with a wave of Spawner. */
	virtual void ArriveInWave(class AEnemyWaveSpawner& Spawner) {}

	/** Grey box look of the type (enemy tactics R20). */
	class UEnemyLookComponent* GetLook() const { return Look; }

	/** Server: fire while CanShootAt(Target), otherwise release the attack. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Attack")
	void UpdateFiring(const AActor* Target);

	/** Orientation while the enemy has a target; without one it always turns to its movement. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Movement")
	EEnemyOrientationMode CombatOrientation = EEnemyOrientationMode::Strafe;

	/** Called by the AI controller when it gains / loses a target: switches the orientation mode. */
	void SetHasTarget(bool bHasTarget);

	UFUNCTION(BlueprintPure, Category = "Enemy|Movement")
	EEnemyOrientationMode GetOrientationMode() const { return OrientationMode; }

	/** Server: while held the body keeps facing where it does, whatever its target and its way. */
	void HoldFacing(bool bHold);

	/** The dead body stays until the level ends. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy")
	bool bBodyStays = false;

	/** Seconds from the end of its fall until the dead body is destroyed and its remains lie there; of a body that stays: until they do. */
	UPROPERTY(EditDefaultsOnly, Category = "Enemy", meta = (ClampMin = 0.01))
	float DeathLifeSpan = 0.f;

#if WITH_EDITOR
	/** Health, speed, body life time and the attack's numbers are set. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: health reached zero; the enemy stopped and will disappear after DeathLifeSpan. */
	UPROPERTY(BlueprintAssignable, Category = "Enemy")
	FEnemyDiedDynamic OnDied;

	FEnemyDiedNative& GetDiedDelegate() { return DiedDelegate; }

	/** Server: this enemy brought another one into play (a summoner's minion); whoever counts this enemy (a wave, an
	 *  arena) counts the minion too (enemy tactics R18). */
	FEnemySummonedNative& GetSummonedDelegate() { return SummonedDelegate; }

	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsDead() const { return bDead; }

	/** A hit staggered it (enemy tactics R3): no attack, no token, it stands still. */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsStaggered() const;

	/** It takes no damage and hits on its weak spots do nothing (the buffer's link). */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	bool IsInvulnerable() const;

	UEnemyStaggerComponent* GetStagger() const { return Stagger; }

	/** What it is made of and what is left of it (death effects). */
	UEnemyDeathComponent* GetDeath() const { return Death; }

	/** The circle it appears and vanishes in; until the circle is at its top the enemy does nothing and takes nothing. */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	UEnemyMaterializationComponent* GetMaterialization() const { return Materialization; }

	/** What it takes of pushes; its numbers are per enemy class (push and stun R3). */
	UPushableComponent* GetPushable() const { return Pushable; }

	UDeathRagdollComponent* GetDeathRagdoll() const { return DeathRagdoll; }

	/** Tells every machine the hits it takes, so its animation can show them (enemy hit reactions R3). A type whose body
	 *  tells more replaces the class of the subobject "Body". */
	UFUNCTION(BlueprintPure, Category = "Enemy")
	UEnemyBodyHitsComponent* GetBodyHits() const { return BodyHits; }

	/** Below Threat.RetreatHealthFraction it retreats to the far edge of its band (enemy tactics R4). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tactics")
	bool bCanRetreat = true;

	/** Who of this class takes cover, by role (enemy tactics R9). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Tactics")
	FEnemyCoverUseByRole CoverUse;

	/** Damaged within Threat.UnderFireTime. */
	bool IsUnderFire() const;

	/** Wounded and allowed to retreat. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Tactics")
	bool IsRetreating() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Server: stop, leave the group and go away after DeathLifeSpan (health depleted; types may die on their own). */
	void Die();

	/** Every machine: it died, its lights go out. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy")
	void OnBodyDied();

private:
	void GrantAttack();

	void ApplyOrientationMode(EEnemyOrientationMode Mode);

	FEnemyDiedNative DiedDelegate;
	FEnemySummonedNative SummonedDelegate;
	/** Every machine: nobody runs into the dead body, shots pass through it. */
	void RemoveDeadCollision();

	UFUNCTION()
	void OnRep_Dead();

	UPROPERTY(ReplicatedUsing = OnRep_Dead)
	bool bDead = false;

	int32 EnemyLevel = 1;
	EEnemyOrientationMode OrientationMode = EEnemyOrientationMode::OrientToMovement;
	bool bFacingHeld = false;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UAbilitySystemComponent> Gas;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UGasDamageReceiverComponent> DamageReceiver;

	/** Its abilities; the blueprint lists them here, the behaviour tree uses them. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyAbilitiesComponent> Abilities;

	/** One-shot animations (fire) from this enemy type's anim set (locomotion). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UCharacterActionAnimComponent> ActionAnims;

	/** Off: a type dies by its own clip (DeathEffects R1); only those that still wait for a body of their own ragdoll (locomotion R20). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UDeathRagdollComponent> DeathRagdoll;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyDeathComponent> Death;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyMaterializationComponent> Materialization;

	/** Staggers the enemy on heavy damage (enemy tactics R3); its settings are per enemy class. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UEnemyStaggerComponent> Stagger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPushableComponent> Pushable;

	/** The outline of a stunned body (push and stun R20). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UStunOutlineComponent> StunOutline;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UEnemyBodyHitsComponent> BodyHits;

	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<UPlasmedLookComponent> PlasmedLook;

	/** Grey box parts and accent colour of this type (enemy tactics R20); types set its Look. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UEnemyLookComponent> Look;

	/** Projectiles start here (tagged "Muzzle"). */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USceneComponent> Muzzle;

	/** Head weak spot at the top of the capsule (enemy tactics R23); types move or resize it, or do
	 *  without it (FObjectInitializer::DoNotCreateDefaultSubobject). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UEnemyWeakSpotComponent> HeadWeakSpot;

	UPROPERTY()
	TObjectPtr<UHealthAttributeSet> HealthAttributes;

	UPROPERTY()
	TObjectPtr<UAttackAttributeSet> AttackAttributes;

	bool bFiring = false;
};
