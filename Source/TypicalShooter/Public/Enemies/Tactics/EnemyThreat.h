// Reactions to the player's threat (enemy tactics R4): a wounded enemy retreats to the far edge of its role band and
// attacks less often. Pure helpers; AEnemyCharacter decides "retreating", the controller and the director act on it.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyRoleStand.h"
#include "EnemyThreat.generated.h"

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyThreatSettings
{
	GENERATED_BODY()

	/** Below this share of max health an enemy that can retreat does (AEnemyCharacter::bCanRetreat). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Threat", meta = (ClampMin = "0", ClampMax = "1"))
	float RetreatHealthFraction = 0.3f;

	/** A retreating enemy stands in this far share of its role band. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Threat", meta = (ClampMin = "0.05", ClampMax = "1"))
	float RetreatBandShare = 0.25f;

	/** Hit within this time: under fire (R4). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Threat", meta = (ClampMin = "0", Units = "s"))
	float UnderFireTime = 2.f;

	/** A hidden enemy the target sees this long has its cover flanked (R11). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Threat", meta = (ClampMin = "0", Units = "s"))
	float FlankedTime = 1.f;
};

namespace EnemyThreat
{
	/** Alive and below Fraction of max health. */
	TYPICALSHOOTER_API bool IsWounded(float Health, float MaxHealth, float Fraction);

	/** The far Share of Band. */
	TYPICALSHOOTER_API FEnemyDistanceBand RetreatBand(const FEnemyDistanceBand& Band, float Share);
}
