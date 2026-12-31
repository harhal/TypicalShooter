// A leech with fixed numbers: the tests of its rules do not depend on the hand-edited BP_Enemy_Leech.

#pragma once

#include "Enemies/Abilities/EnemyDrinkAbility.h"
#include "Enemies/Abilities/EnemyLeechBiteAbility.h"
#include "Enemies/Types/EnemyLeech.h"
#include "TestLeech.generated.h"

/** Drinks a puddle within 200 cm in half a second. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestDrinkAbility : public UEnemyDrinkAbility
{
	GENERATED_BODY()

public:
	UTestDrinkAbility();
};

/** From 600 cm: half a second of crouching, a jump of at most a second, half a second to shoot it off. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestLeechBiteAbility : public UEnemyLeechBiteAbility
{
	GENERATED_BODY()

public:
	UTestLeechBiteAbility();
};

/** 100 health, a tank for two portions, a shot is remembered for 5 s, a hit of 30 health staggers it. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyLeech : public AEnemyLeech
{
	GENERATED_BODY()

public:
	ATestEnemyLeech(const FObjectInitializer& ObjectInitializer);
};
