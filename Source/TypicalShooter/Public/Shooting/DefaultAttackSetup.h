// Attack abilities of the starting weapon receivers (the starting set, BP_FirstPersonCharacter): a single-projectile ability and a
// 7-pellet one.

#pragma once

#include "CoreMinimal.h"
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
