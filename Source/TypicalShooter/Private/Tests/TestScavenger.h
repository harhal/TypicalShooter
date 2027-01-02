// A scavenger with fixed numbers: the tests of its rules do not depend on the hand-edited BP_Enemy_Scavenger.

#pragma once

#include "Enemies/Abilities/EnemyDockAbility.h"
#include "Enemies/Abilities/EnemyShredAbility.h"
#include "Enemies/Types/EnemyScavenger.h"
#include "TestScavenger.generated.h"

/** Within 100 cm of where it turns: turns for half a second, goes in for one. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestDockAbility : public UEnemyDockAbility
{
	GENERATED_BODY()

public:
	UTestDockAbility();
};

/** Within 100 cm, for half a second. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestShredAbility : public UEnemyShredAbility
{
	GENERATED_BODY()

public:
	UTestShredAbility();
};

/** 100 health, a tank for 4 units, waits within 400 cm of a taken station. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyScavenger : public AEnemyScavenger
{
	GENERATED_BODY()

public:
	ATestEnemyScavenger();
};

/** Its only ability is the real grip, GA_Enemy_Grip. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestGrippingScavenger : public ATestEnemyScavenger
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
};
