// Test-only projectiles, abilities and a dummy with fixed numbers: behaviour tests do not depend on the hand-edited blueprints.

#pragma once

#include "CoreMinimal.h"
#include "Grenade/GrenadeGameplayAbility.h"
#include "Grenade/GrenadeProjectile.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/ShotProjectile.h"
#include "Shooting/TargetDummy.h"
#include "TestShooting.generated.h"

namespace TestShooting
{
	/** 5000 cm/s, gone after 100 m. */
	/** Stops in its first hit; a smaller DamageLoss makes it pierce, losing that share in every target. */
	TYPICALSHOOTER_API FProjectileShotParams ShotParams(float DamageLoss = 1.f);
}

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestShotProjectile : public AShotProjectile
{
	GENERATED_BODY()

public:
	ATestShotProjectile();
};

/** What an upgrade makes a weapon fire instead. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestRocket : public ATestShotProjectile
{
	GENERATED_BODY()
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestGrenade : public AGrenadeProjectile
{
	GENERATED_BODY()

public:
	ATestGrenade();
};

/** 100 health, a capsule of 40 x 90 cm. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestDummy : public ATargetDummy
{
	GENERATED_BODY()

public:
	ATestDummy();
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestAttackAbility : public UAttackGameplayAbility
{
	GENERATED_BODY()

public:
	UTestAttackAbility();
};

/** Seven projectiles: the centre and a ring of six. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestShotgunAbility : public UTestAttackAbility
{
	GENERATED_BODY()

public:
	UTestShotgunAbility();
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestGrenadeAbility : public UGrenadeGameplayAbility
{
	GENERATED_BODY()

public:
	UTestGrenadeAbility();
};
