// The piles of scrap on the level (DeathEffects R7, R11): puts a new one on the floor, and the oldest over the limit goes away.
// Works on the server; the piles replicate themselves.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "ScrapPileSubsystem.generated.h"

class AScrapPile;

UCLASS()
class TYPICALSHOOTER_API UScrapPileSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Server: a pile on the floor under From, turned to Yaw. Null: no floor there, no limit set, or not the server. */
	AScrapPile* Leave(TSubclassOf<AScrapPile> Class, const FVector& From, double Yaw);

	/** The oldest first. */
	TArray<AScrapPile*> GetPiles() const;

private:
	void RemoveOldest(int32 MaxPiles);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AScrapPile>> Piles;
};
