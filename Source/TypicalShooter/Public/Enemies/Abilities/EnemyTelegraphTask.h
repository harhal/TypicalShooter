// Ability task for the graphs of the enemies' abilities (enemy behaviour trees R4): shows a telegraph on the enemy and goes
// on when it runs out. An ability that ends earlier takes the telegraph back.

#pragma once

#include "Abilities/Tasks/AbilityTask.h"
#include "EnemyTelegraphTask.generated.h"

class UEnemyTelegraphComponent;
enum class EEnemyTelegraphKind : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnemyTelegraphTaskPin);

UCLASS()
class TYPICALSHOOTER_API UEnemyTelegraphTask : public UAbilityTask
{
	GENERATED_BODY()

public:
	/** The telegraph ran out: the attack goes off now. */
	UPROPERTY(BlueprintAssignable)
	FEnemyTelegraphTaskPin OnFinished;

	/** Location: where the sign is, zero for on the enemy; Target: who it aims at, if anyone. */
	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true"))
	static UEnemyTelegraphTask* TelegraphAndWait(UGameplayAbility* OwningAbility, EEnemyTelegraphKind Kind, float Duration, FVector Location, AActor* Target);

	virtual void Activate() override;

protected:
	virtual void OnDestroy(bool bInOwnerFinished) override;

private:
	void HandleFinished(EEnemyTelegraphKind FinishedKind);

	UPROPERTY()
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY()
	TObjectPtr<AActor> Target;

	EEnemyTelegraphKind Kind{};
	float Duration = 0.f;
	FVector Location = FVector::ZeroVector;
	bool bRunning = false;
};
