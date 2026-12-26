// Test-only listener of an enemy body with states: remembers what it was told, as an animation blueprint would.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "EnemyBodyStateListener.generated.h"

UCLASS()
class UEnemyBodyStateListener : public UObject
{
	GENERATED_BODY()

public:
	TArray<EEnemyBodyState> States;
	TArray<bool> Instants;
	TArray<FVector> Hits;
	TArray<float> Damages;

	void Listen(UEnemyBodyStateComponent& Body)
	{
		Body.OnStateChanged.AddUniqueDynamic(this, &UEnemyBodyStateListener::HandleState);
		ListenHits(Body);
	}

	void ListenHits(UEnemyBodyHitsComponent& Body)
	{
		Body.OnHit.AddUniqueDynamic(this, &UEnemyBodyStateListener::HandleHit);
	}

private:
	UFUNCTION()
	void HandleState(const EEnemyBodyState NewState, const bool bInstant)
	{
		States.Add(NewState);
		Instants.Add(bInstant);
	}

	UFUNCTION()
	void HandleHit(const FVector Direction, const float Damage)
	{
		Hits.Add(Direction);
		Damages.Add(Damage);
	}
};
