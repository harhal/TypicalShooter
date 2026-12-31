// The blood on the level's floor (BloodAndLeech R3): spilled blood runs into the puddles close by, the rest makes new ones, and
// the oldest over the limit goes away. Works on the server; the puddles replicate themselves.

#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "BloodPuddleSubsystem.generated.h"

class ABloodPuddle;
class UBloodRules;
struct FHitResult;

UCLASS()
class TYPICALSHOOTER_API UBloodPuddleSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Server: Portions of blood fall on the floor under From. False: no floor there, nothing is spilled. */
	bool Spill(const FVector& From, float Portions);

	/** The oldest first. */
	TArray<ABloodPuddle*> GetPuddles() const;

private:
	/** Fills the puddles close to At; returns what is left. */
	float PourIntoPuddles(const FVector& At, float Portions, float MergeDistance, bool& bOutPuddleNear) const;
	void AddPuddle(const FHitResult& Floor, float Portions, const UBloodRules& Rules);
	void RemoveOldest(int32 MaxPuddles);

	UPROPERTY(Transient)
	TArray<TObjectPtr<ABloodPuddle>> Puddles;
};
