// Test-only enemy type (enemy tactics, block C): records what the AI asks of its attack instead of shooting.

#pragma once

#include "CoreMinimal.h"
#include "Tests/TestEnemies.h"
#include "EnemiesTypesTestEnemy.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class AEnemiesTypesTestEnemy : public ATestEnemy
{
	GENERATED_BODY()

public:
	AEnemiesTypesTestEnemy(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer) {}

	/** bMayAttack of every UpdateAttack call. */
	TArray<bool> Updates;
	int32 Stops = 0;

	virtual void UpdateAttack(const AActor* Target, const bool bMayAttack) override { Updates.Add(bMayAttack); }
	virtual void StopAttack() override { ++Stops; }
};
