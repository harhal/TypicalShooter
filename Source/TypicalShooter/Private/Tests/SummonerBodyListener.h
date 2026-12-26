// Test-only listener of the summoner's body: remembers what it was told, as its animation blueprint would.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/SummonerBodyComponent.h"
#include "SummonerBodyListener.generated.h"

UCLASS()
class USummonerBodyListener : public UObject
{
	GENERATED_BODY()

public:
	TArray<ESummonerBodyState> States;
	TArray<bool> Instants;
	TArray<FVector> Hits;
	TArray<float> Damages;

	void Listen(USummonerBodyComponent& Body)
	{
		Body.OnStateChanged.AddUniqueDynamic(this, &USummonerBodyListener::HandleState);
		Body.OnHit.AddUniqueDynamic(this, &USummonerBodyListener::HandleHit);
	}

private:
	UFUNCTION()
	void HandleState(const ESummonerBodyState NewState, const bool bInstant)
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
