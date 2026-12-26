// Test-only enemies with fixed numbers: behaviour tests do not depend on the hand-edited BP_Enemy* blueprints.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemySummoner.h"
#include "TestEnemies.generated.h"

namespace TestEnemies
{
	/** Stand 800-1600 cm from the target. */
	TYPICALSHOOTER_API FEnemyStandSettings StandSettings();

	/** The ability blueprint GA_* the enemies' content uses, as its only one; before its BeginPlay. */
	TYPICALSHOOTER_API void SetAbilities(AEnemyCharacter& Enemy, TConstArrayView<const TCHAR*> Names);

	/** Enemy's granted ability with the tag. */
	template <class TAbility>
	TAbility* Ability(const AEnemyCharacter& Enemy, const FGameplayTag Tag)
	{
		return Cast<TAbility>(Enemy.GetAbilities()->Find(Tag));
	}
}

/** Shooter: 60 health, bursts of three 4 damage shots. */
UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemy : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	ATestEnemy(const FObjectInitializer& ObjectInitializer);
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestHazardZone : public AEnemyHazardZone
{
	GENERATED_BODY()

public:
	ATestHazardZone();
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyBuffer : public AEnemyBuffer
{
	GENERATED_BODY()

public:
	ATestEnemyBuffer();

protected:
	virtual void BeginPlay() override;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyCaster : public AEnemyCaster
{
	GENERATED_BODY()

public:
	ATestEnemyCaster();

protected:
	virtual void BeginPlay() override;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyCyberDog : public AEnemyCyberDog
{
	GENERATED_BODY()

public:
	ATestEnemyCyberDog();

protected:
	virtual void BeginPlay() override;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyHacker : public AEnemyHacker
{
	GENERATED_BODY()

public:
	ATestEnemyHacker();

protected:
	virtual void BeginPlay() override;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemyImpDrone : public AEnemyImpDrone
{
	GENERATED_BODY()

public:
	ATestEnemyImpDrone();

protected:
	virtual void BeginPlay() override;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestEnemySummoner : public AEnemySummoner
{
	GENERATED_BODY()

public:
	ATestEnemySummoner();

protected:
	virtual void BeginPlay() override;
};
