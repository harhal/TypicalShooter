// Staggering (enemy tactics R3): damage summed over a short window; reaching a share of max health staggers the enemy for
// a moment, then a cooldown. Pure logic; UEnemyStaggerComponent feeds it and applies the result.

#pragma once

#include "CoreMinimal.h"
#include "EnemyStagger.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyStaggerSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stagger")
	bool bEnabled = true;

	/** Share of max health that staggers when taken within Window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stagger", meta = (ClampMin = "0.01", ClampMax = "1"))
	float Threshold = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stagger", meta = (ClampMin = "0.05", Units = "s"))
	float Window = 1.f;

	/** How long a stagger stops the enemy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stagger", meta = (ClampMin = "0", Units = "s"))
	float Duration = 0.8f;

	/** After a stagger ends, no new one for this long. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stagger", meta = (ClampMin = "0", Units = "s"))
	float Cooldown = 2.f;
};

struct TYPICALSHOOTER_API FEnemyStaggerMeter
{
	/** Records Damage taken at Now; true when this starts a stagger. */
	bool AddDamage(float Damage, float MaxHealth, double Now, const FEnemyStaggerSettings& Settings);

	bool IsStaggered(double Now) const { return Now < StaggerEnd; }

private:
	struct FHit
	{
		double Time = 0.0;
		float Damage = 0.f;
	};

	TArray<FHit> Hits;
	double StaggerEnd = -UE_BIG_NUMBER;
	double CooldownEnd = -UE_BIG_NUMBER;
};
