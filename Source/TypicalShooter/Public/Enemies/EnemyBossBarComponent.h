// Makes its enemy a boss of the HUD (BossCentaur R27): every machine shows its name, health and phases from the moment it appears
// until it dies. All of it is replicated by the enemy already; it is relevant to every player, however far.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EnemyBossBarComponent.generated.h"

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyBossBarComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyBossBarComponent();

	/** The boss's name over the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Boss Bar")
	FText Name;

#if WITH_EDITOR
	/** It has a name. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Report() const;
};
