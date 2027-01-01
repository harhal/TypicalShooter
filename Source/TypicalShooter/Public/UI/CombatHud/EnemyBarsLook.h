// Looks and times of the bars over the enemies (push and stun R19-R20f); set in the Combat HUD settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"
#include "EnemyBarsLook.generated.h"

USTRUCT()
struct FEnemyBarsLook
{
	GENERATED_BODY()

	/** Of the health bar near by, screen pixels, without its frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0))
	FIntPoint HealthSize = FIntPoint::ZeroValue;

	/** Around a bar, screen pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0))
	int32 Frame = 0;

	/** A bar never gets thinner than this, screen pixels. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0))
	int32 MinThickness = 0;

	/** Up to this distance the bars are of their full size, then they shrink with it. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0, Units = "cm"))
	float FullSizeDistance = 0.f;

	/** They shrink no further than to this share. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0, ClampMax = 1))
	float MinScale = 0.f;

	/** Over the top of the enemy's capsule. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0, Units = "cm"))
	float Height = 0.f;

	/** They stay this long after the last hit, then fade out. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float ShownTime = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float FadeTime = 0.f;

	/** The trail of the health just lost stays this long, then catches up with the bar. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float TrailHoldTime = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float TrailCatchUpTime = 0.f;

	/** How often it is checked whether a wall hides the enemy. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float SightInterval = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor HealthColor = EHudColor::Panel;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor TrailColor = EHudColor::Panel;

	/** Behind what is filled: shows where a bar ends. */
	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor BackColor = EHudColor::Panel;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor FrameColor = EHudColor::Panel;
};
