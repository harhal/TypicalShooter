// The centaur's rocket storm (BossCentaur R8): with the bucket down it launches rockets from its back over VolleyTime; each time one
// goes at every living player: the first at where the player stands, the others around where the player is by then. The order of
// the steps is the blueprint's graph.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyRocketsAbility.generated.h"

class AEnemyRocket;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0"))
	int32 RocketsPerPlayer = 0;

	/** From the first launch to the last. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "s"))
	float VolleyTime = 0.f;

	/** All but the first land this far from the player: near enough to press, too far apart to kill at once. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "cm"))
	float MinSpread = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "cm"))
	float MaxSpread = 0.f;

	/** The floor under a player is looked for this far down; without one no rocket goes there. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "cm"))
	float FloorProbe = 0.f;

	/** Standing with the bucket down after the volley. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Rockets", meta = (ClampMin = "0", Units = "s"))
	float RecoverTime = 0.f;

	/** The bucket goes to the floor. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Rockets")
	void Brace();

	/** The rockets go off one after another from now on. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Rockets")
	void StartVolley();

	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	/** One rocket at every living player. */
	void LaunchAtPlayers(AEnemyCharacter& Enemy, bool bFirst);
	bool FindFloor(const APawn& Player, const FVector& Offset, FVector& OutSpot) const;

	int32 Launched = 0;
	/** At every player in this volley. */
	int32 VolleySize = 0;
	double VolleyStart = 0.0;
	bool bVolley = false;
};
