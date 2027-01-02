// A service robot goes into the station that is claimed for it (ServiceRobots R2): turns its back to the bay, goes in backwards and
// stays there until it is gone. It has no graph: the blueprint made of it only holds the numbers.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyDockAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyDockAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UEnemyDockAbility();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dock", meta = (ClampMin = "0", Units = "s"))
	float TurnTime = 0.f;

	/** The length of the clip it goes in with. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dock", meta = (ClampMin = "0", Units = "s"))
	float EnterTime = 0.f;

	/** It stands in front of a free station that is claimed for it. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	/** On the way from Start to End, its feet at the height where they were. */
	static void Place(AEnemyCharacter& Enemy, const FTransform& Start, const FTransform& End, float Share);
	void GoIn(AEnemyCharacter& Enemy);

	FTransform StartedAt;
	float Elapsed = 0.f;
};
