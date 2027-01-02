// The scavenger DM-PR (ServiceRobots R15-R19): a service robot that brings scrap to the recycling station. It attacks like the cyber
// dog, whose place it takes. What it does and when is its behaviour tree's; here is what it is after. Body: ScavengerBody.

#pragma once

#include "Enemies/Types/EnemyCyberDog.h"
#include "EnemyScavenger.generated.h"

class AScrapPile;
class UCargoCellsComponent;
class UCargoComponent;
class UServiceRobotAlertComponent;
class UServiceRobotComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyScavenger : public AEnemyCyberDog
{
	GENERATED_BODY()

public:
	AEnemyScavenger();

	UCargoComponent* GetCargo() const { return Cargo; }
	UServiceRobotComponent* GetService() const { return Service; }

	UServiceRobotAlertComponent* GetAlert() const { return Alert; }

	/** The player it attacks; else, while there is room, the nearest pile of scrap; else, with cargo, a station. */
	virtual AActor* ChooseTarget() const override;
	virtual void SkipTarget(const AActor& Unreachable) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

	/** Every machine: it works or attacks now, the lights (R11). bInstant: it was so when this machine first saw it. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Enemy|Scavenger")
	void OnAttackingChanged(bool bAttacking, bool bInstant);

private:
	AScrapPile* FindNearestPile() const;

	/** Server: piles without a way to them. */
	TArray<TWeakObjectPtr<const AActor>> Skipped;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Scavenger")
	TObjectPtr<UCargoCellsComponent> Cells;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Scavenger")
	TObjectPtr<UCargoComponent> Cargo;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Scavenger")
	TObjectPtr<UServiceRobotComponent> Service;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Scavenger")
	TObjectPtr<UServiceRobotAlertComponent> Alert;
};
