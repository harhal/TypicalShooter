// A tie parasite with fixed numbers: the tests of its rules do not depend on the hand-edited BP_Enemy_TieParasite.

#pragma once

#include "Enemies/Abilities/EnemyHostLeapAbility.h"
#include "Enemies/Abilities/EnemyTieStingAbility.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "TestTieParasite.generated.h"

/** From 600 cm: half a second of crouching, a jump of at most a second. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestHostLeapAbility : public UEnemyHostLeapAbility
{
	GENERATED_BODY()

public:
	UTestHostLeapAbility();
};

/** Loose: 150 cm, 10 damage, rises for half a second and aims for the first 0.3 s of it. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestTieNipAbility : public UEnemyTieStingAbility
{
	GENERATED_BODY()

public:
	UTestTieNipAbility();
};

/** The same from a worker's neck: 400 cm. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestTieStingAbility : public UTestTieNipAbility
{
	GENERATED_BODY()

public:
	UTestTieStingAbility();
};

/** 40 health, looks for workers within 1500 cm, sits on the worker's upper chest. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyTieParasite : public AEnemyTieParasite
{
	GENERATED_BODY()

public:
	ATestEnemyTieParasite(const FObjectInitializer& ObjectInitializer);
};
