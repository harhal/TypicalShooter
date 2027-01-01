// The piles of scrap on the level (DeathEffects R7, R11): what falls out of a robot goes into the piles close by, the rest makes new
// ones, and the oldest over the limit goes away. Works on the server; the piles replicate themselves.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "ScrapPileSubsystem.generated.h"

class AScrapPile;
struct FHitResult;
struct FScrapSource;

UCLASS()
class TYPICALSHOOTER_API UScrapPileSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Server: Amount (1 is a full pile) falls on the floor under From, turned to Yaw. False: no floor there, nothing is left. */
	bool Leave(float Amount, const FVector& From, double Yaw);

	/** The level's floor under From, at most UScrapSettings::FloorReach down. */
	static bool FindFloor(const UWorld& World, const FVector& From, FHitResult& OutFloor);

	/** The oldest first. */
	TArray<AScrapPile*> GetPiles() const;

private:
	/** Fills the piles close to Source; returns what is left. */
	float FillPiles(float Amount, FScrapSource& Source) const;

	/** How far the nearest pile is from Place. */
	double FindRoom(const FVector& Place) const;

	/** Under if no pile is in the way there; else the floor around From that is farthest from the other piles, not behind a wall. */
	FHitResult FindFreeFloor(const FVector& From, double Yaw, const FHitResult& Under) const;

	void AddPile(UClass* Class, const FHitResult& Floor, double Yaw, float Amount, const FScrapSource& Source);
	void RemoveOldest(int32 MaxPiles);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AScrapPile>> Piles;
};
