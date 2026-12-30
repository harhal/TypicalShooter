// Attack slots, attack parameters and the resolved per-shot stats read from attributes.

#pragma once

#include "CoreMinimal.h"
#include "Shooting/ShotDamage.h"
#include "Templates/SubclassOf.h"
#include "AttackTypes.generated.h"

/** Which attack attributes: primary (the weapon slot, LMB / RT) or alternate (RMB / LT; no receiver grants it until the grenade ability). */
UENUM(BlueprintType)
enum class EAttackSlot : uint8
{
	Primary,
	Alternate,
};

/** Numeric parameter of an attack. Every slot has one attribute per value (UAttackAttributeSet). */
UENUM(BlueprintType)
enum class EAttackAttribute : uint8
{
	FireStartDistance,
	FireEndDistance,
	PatternScale,
	ShotsPerBurst,
	ShotInterval,
	BurstInterval,
	ProjectileSpeed,
	GravityScale,
	DamageLoss,
	/** Aim kick up per shot, degrees (receiver abilities R12). Keep the recoil block before the damage block. */
	RecoilPitch,
	/** Largest random sideways aim kick per shot, degrees. */
	RecoilYaw,
	/** Spread added per shot, degrees of random deviation of the shot direction. */
	SpreadPerShot,
	/** Largest spread, degrees. */
	SpreadMax,
	/** Spread lost per second. */
	SpreadRecovery,
	DamagePhysical,
	DamageAcid,
	DamageElectric,
	DamagePlasma,
	DamageIce,
	DamageRadiation,
	Count UMETA(Hidden),
};

class UGameplayAbility;

/** Ability input ids (FGameplayAbilitySpec::InputID) bound by UAttackInputComponent. */
UENUM(BlueprintType)
enum class EAttackInputID : uint8
{
	None,
	PrimaryAttack,
	/** Grenade throw (receiver abilities R5): RMB / LT. */
	Grenade,
	/** Ground jump (power grid R6c); bound to the character's JumpAction. */
	Jump,
	/** Q / LB: active cooling of the shield, held (item upgrades R20); a shield receiver raises its shield (receiver abilities R5). */
	Shield,
	/** Sprint (locomotion R2): Left Shift held / L3 toggles. */
	Sprint,
	/** Active cooling of the weapon in hand (item upgrades R20): R / B held. */
	Cooling,
	/** Dodge (item upgrades R24): Left Alt / RB. */
	Dodge,
};

/** All parameters of one attack slot, resolved and clamped (R3) — what the attack ability works with. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FAttackStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Attack") float FireStartDistance = 0.f;
	/** Never less than FireStartDistance. */
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float FireEndDistance = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float PatternScale = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") int32 ShotsPerBurst = 1;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float ShotInterval = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float BurstInterval = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float ProjectileSpeed = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float GravityScale = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float DamageLoss = 1.f;
	/** Aim kick per shot: pitch up and largest random yaw, degrees (receiver abilities R12). */
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float RecoilPitch = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float RecoilYaw = 0.f;
	/** Spread growth per shot, its maximum (degrees) and recovery (degrees per second). */
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float SpreadPerShot = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float SpreadMax = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "Attack") float SpreadRecovery = 0.f;
	/** Damage per hit by type (Damage.Type.* tags). */
	UPROPERTY(BlueprintReadOnly, Category = "Attack") FShotDamage Damage;
};
