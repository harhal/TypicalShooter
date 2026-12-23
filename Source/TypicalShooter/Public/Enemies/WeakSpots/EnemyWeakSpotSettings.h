// Weak spots of all enemies: Project Settings -> Game -> Enemy Weak Spots. Damage per kind and the look of the marker and of
// the sparks a hit throws.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/WeakSpots/EnemyWeakSpots.h"
#include "Engine/DeveloperSettings.h"
#include "EnemyWeakSpotSettings.generated.h"

/** The burst of cubes at a weak spot hit. */
USTRUCT()
struct FEnemyWeakSpotSparksLook
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Sparks", meta = (ClampMin = "0"))
	int32 Count = 0;

	/** Side of a cube at the start; it shrinks to nothing over Lifetime. */
	UPROPERTY(EditAnywhere, Category = "Sparks", meta = (ClampMin = "0", Units = "cm"))
	float Size = 0.f;

	UPROPERTY(EditAnywhere, Category = "Sparks", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float Speed = 0.f;

	/** Added to the random direction: 0 = every way alike, 1 = mostly up. */
	UPROPERTY(EditAnywhere, Category = "Sparks", meta = (ClampMin = "0"))
	float UpBias = 0.f;

	/** Vertical acceleration, cm/s2 (negative = falls). */
	UPROPERTY(EditAnywhere, Category = "Sparks")
	float Gravity = 0.f;

	UPROPERTY(EditAnywhere, Category = "Sparks", meta = (ClampMin = "0"))
	float Glow = 0.f;

	UPROPERTY(EditAnywhere, Category = "Sparks", meta = (ClampMin = "0", Units = "s"))
	float Lifetime = 0.f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Enemy Weak Spots"))
class TYPICALSHOOTER_API UEnemyWeakSpotSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Damage multiplier of every kind; a weak spot with its own DamageMultiplier ignores it. */
	UPROPERTY(Config, EditAnywhere, Category = "Damage")
	TMap<EEnemyWeakSpotKind, float> Multipliers;

	/** Side of the marker cube in radii of the weak spot. */
	UPROPERTY(Config, EditAnywhere, Category = "Marker", meta = (ClampMin = "0"))
	float MarkerSize = 0.f;

	/** Emissive strength of the marker, and while it flashes after a hit. */
	UPROPERTY(Config, EditAnywhere, Category = "Marker", meta = (ClampMin = "0"))
	float MarkerGlow = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Marker", meta = (ClampMin = "0"))
	float FlashGlow = 0.f;

	/** How long the marker flashes white after a hit. */
	UPROPERTY(Config, EditAnywhere, Category = "Marker", meta = (ClampMin = "0", Units = "s"))
	float FlashTime = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Sparks")
	FEnemyWeakSpotSparksLook Sparks;
};
