// The scavenger DM-PR (ServiceRobots R15-R19): a service robot that brings scrap to the recycling station. It attacks like the cyber
// dog, whose place it takes. What it does and when is its behaviour tree's; here is what it is after. Body: ScavengerBody.

#pragma once

#include "Enemies/Types/EnemyCyberDog.h"
#include "EnemyScavenger.generated.h"

class UCargoComponent;
class UServiceRobotComponent;

UCLASS()
class TYPICALSHOOTER_API AEnemyScavenger : public AEnemyCyberDog
{
	GENERATED_BODY()

public:
	AEnemyScavenger();

	UCargoComponent* GetCargo() const { return Cargo; }
	UServiceRobotComponent* GetService() const { return Service; }

	/** With cargo: a station. */
	virtual AActor* ChooseTarget() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Enemy|Scavenger")
	TObjectPtr<UCargoComponent> Cargo;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Scavenger")
	TObjectPtr<UServiceRobotComponent> Service;
};
