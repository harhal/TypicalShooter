// Attack abilities of the starting weapon receivers (power grid DefaultLoadout): a single-projectile ability and a
// 7-pellet one, plus the character's starting reserve ammo effect.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Shooting/AttackGameplayAbility.h"
#include "DefaultAttackSetup.generated.h"

/** Single centred projectile. */
UCLASS()
class TYPICALSHOOTER_API UPrimaryAttackAbility : public UAttackGameplayAbility
{
	GENERATED_BODY()

public:
	UPrimaryAttackAbility();
};

/** Centre + ring of six projectiles (the shotgun receiver). */
UCLASS()
class TYPICALSHOOTER_API UShotgunAttackAbility : public UAttackGameplayAbility
{
	GENERATED_BODY()

public:
	UShotgunAttackAbility();
};

/** Instant effect with the starting reserve ammo. Attack parameters are neutral until receivers work (power grid R5a). */
UCLASS()
class TYPICALSHOOTER_API UDefaultAttackStatsEffect : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDefaultAttackStatsEffect();

private:
	void AddReserve(const FGameplayTag& AmmoType, float Value);
};
