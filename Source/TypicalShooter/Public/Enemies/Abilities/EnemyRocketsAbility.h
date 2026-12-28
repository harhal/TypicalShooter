// The centaur's rocket storm (BossCentaur R8): with the bucket down it fires a salvo from its back straight up. At that moment a
// hexagon around where its target stands is marked with circles, evenly; after LandingDelay the rockets fall there, all but at
// once: the players in it have to run out. The zone does not move. The order of the steps is the blueprint's graph.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyRocketsAbility.generated.h"

class AEnemyRocket;

namespace EnemyRocketZone
{
	/** Where the rockets land from the middle of the zone: the cells of a hexagon of Rings around the one in the middle. */
	TYPICALSHOOTER_API TArray<FVector2D> MakeSpots(int32 Rings, float CellRadius);
}

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyRocketsAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** The bucket is down, the rockets come: the player sees it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "s"))
	float WindUpTime = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets")
	TSubclassOf<AEnemyRocket> RocketClass;

	/** Rings of circles around the one in the middle of the zone. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets|Zone", meta = (ClampMin = "0"))
	int32 ZoneRings = 0;

	/** The zone is a hexagon of hexagonal cells, a rocket in the middle of each: from there to the cell's corner. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets|Zone", meta = (ClampMin = "0", Units = "cm"))
	float CellRadius = 0.f;

	/** From the salvo to the first rocket on the floor: the time to run out. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets|Zone", meta = (ClampMin = "0", Units = "s"))
	float LandingDelay = 0.f;

	/** From the first rocket on the floor to the last, in no order. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets|Zone", meta = (ClampMin = "0", Units = "s"))
	float LandingSpread = 0.f;

	/** The rockets leave the launcher one after another within this time. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "s"))
	float VolleyTime = 0.f;

	/** The floor of the zone is looked for this far down from its middle; without floor no rocket goes there. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets|Zone", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	/** Standing with the bucket down after the volley. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "s"))
	float RecoverTime = 0.f;

	/** The bucket goes to the floor. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Rockets")
	void Brace();

	/** Marks the zone around the target and fires the salvo; without a living player nothing. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Rockets")
	void StartVolley();

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	/** The player in the middle of the zone: the target, or another one if it died meanwhile. */
	const APawn* FindMiddle() const;
	/** The floor at Middle + Offset, if a rocket may land there: in the level, not behind a wall of it. */
	bool FindFloor(const FVector& Muzzle, const FVector& Middle, const FVector2D& Offset, FVector& OutSpot) const;
};
