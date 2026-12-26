// The imp drone's take-off (enemy tactics R15, enemy behaviour trees R3): it gives its stealth up for good once the target is
// closer than Range or it is hurt.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "EnemyTakeOffAbility.generated.h"

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyTakeOffAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Enemy|Take Off")
	void TakeOff();

	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
