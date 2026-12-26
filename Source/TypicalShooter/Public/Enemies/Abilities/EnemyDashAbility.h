// The imp drone's dash (enemy tactics R15, enemy behaviour trees R4): it hangs in the air for DashWindUp (a telegraph every
// client sees), dashes straight at where the target stood and at contact (or the dash's end) lights the fuse. Broken while it
// hovers, it flies on; from the dash on only its death stops it. The order of the steps is the blueprint's graph, which
// does not end the ability: the blast does.

#pragma once

#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyDashTask.h"
#include "EnemyDashAbility.generated.h"

class AEnemyImpDrone;

UCLASS(Abstract)
class TYPICALSHOOTER_API UEnemyDashAbility : public UEnemyAbility
{
	GENERATED_BODY()

public:
	/** It hangs in the air this long before the dash. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "0", Units = "s"))
	float DashWindUp = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "1", Units = "CentimetersPerSecond"))
	float DashSpeed = 0.f;

	/** Even a dash at a target right in front lasts this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "0", Units = "s"))
	float MinDashTime = 0.f;

	/** The dash never lasts longer. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "0.05", Units = "s"))
	float MaxDashTime = 0.f;

	/** The dash ends in contact this close to the target (centre to centre). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "0", Units = "cm"))
	float ContactDistance = 0.f;

	/** The dash also ends this close to where the target stood. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "0", Units = "cm"))
	float GoalReach = 0.f;

	/** After the dash the fuse burns this long: the time to run out of the blast. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Dash", meta = (ClampMin = "0", Units = "s"))
	float FuseTime = 0.f;

	/** Stop in the air. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Dash")
	void Hover();

	/** Aim at where the target stands now; no way back from here. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Dash")
	FEnemyDash AimDash();

	/** Hang there until the blast. */
	UFUNCTION(BlueprintCallable, Category = "Enemy|Dash")
	void LightFuse();

	/** Only a flying drone dashes, and the way to the target has to be free. */
	virtual bool CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const override;
	virtual void TickUse(AEnemyCharacter& Enemy, float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnStarted(AEnemyCharacter& Enemy) override;
	virtual void OnEnded(AEnemyCharacter& Enemy, bool bBroken) override;

private:
	AEnemyImpDrone* GetDrone() const;

	bool bDashing = false;
};
