// Ability task for the graphs of the enemies' abilities (enemy behaviour trees R4): throws the enemy in a straight line, with
// no friction or gravity, until it reaches the goal, touches Contact or the time is up. It does not follow a target that
// steps aside. The ability's command that aims fills the dash.

#pragma once

#include "Abilities/Tasks/AbilityTask.h"
#include "Engine/EngineTypes.h"
#include "EnemyDashTask.generated.h"

USTRUCT(BlueprintType)
struct FEnemyDash
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	float Speed = 0.f;

	/** It never lasts longer, seconds. */
	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	float Duration = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	FVector Goal = FVector::ZeroVector;

	/** It gathers speed over this time and slows down over the last BrakeDistance to the goal; 0: at once. */
	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	float AccelerationTime = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	float BrakeDistance = 0.f;

	/** Close enough to the goal. */
	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	float GoalReach = 0.f;

	/** Ends it too, when this close; none: only the goal and the time. */
	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	TObjectPtr<AActor> Contact;

	UPROPERTY(BlueprintReadWrite, Category = "Dash")
	float ContactDistance = 0.f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FEnemyDashTaskPin);

UCLASS()
class TYPICALSHOOTER_API UEnemyDashTask : public UAbilityTask
{
	GENERATED_BODY()

public:
	UEnemyDashTask();

	/** It has arrived, touched the target or run out of time; the enemy stands. */
	UPROPERTY(BlueprintAssignable)
	FEnemyDashTaskPin OnFinished;

	UFUNCTION(BlueprintCallable, Category = "Ability|Tasks", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true"))
	static UEnemyDashTask* DashAndWait(UGameplayAbility* OwningAbility, FEnemyDash Dash);

	/** Ends the dash now, as if it had arrived. */
	void Finish();

	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;

protected:
	virtual void OnDestroy(bool bInOwnerFinished) override;

private:
	void StopDash();
	bool IsOver(const FVector& Location) const;
	FVector GetVelocity(const FVector& Location) const;

	UPROPERTY()
	FEnemyDash Dash;

	double StartTime = 0.0;
	TEnumAsByte<EMovementMode> ModeBefore = MOVE_None;
	bool bDashing = false;
};
