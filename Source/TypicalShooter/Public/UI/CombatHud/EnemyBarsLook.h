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

	/** Of the stun bar under it, screen pixels: thinner. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0))
	int32 StunThickness = 0;

	/** Of the notch that holds the last peak of the stun. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 0))
	int32 PeakWidth = 0;

	/** Of a stripe of the guarded stun bar, and of the gap after it. */
	UPROPERTY(Config, EditAnywhere, Category = "Size", meta = (ClampMin = 1))
	int32 HatchStep = 0;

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

	/** Before its end a stun blinks this long: the bar and the outline of the body together. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float BlinkTime = 0.f;

	/** It is dark this long, then lit as long. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float BlinkStep = 0.f;

	/** The frame of the stun bar lights up when a push is resisted to the full. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float GlintTime = 0.f;

	/** How often it is checked whether a wall hides the enemy. */
	UPROPERTY(Config, EditAnywhere, Category = "Time", meta = (ClampMin = 0, Units = "s"))
	float SightInterval = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor HealthColor = EHudColor::Panel;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor TrailColor = EHudColor::Panel;

	/** Of the stun that builds up, its peak and the guard: dim, bright means stunned. */
	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor BuildupColor = EHudColor::Panel;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor StunnedColor = EHudColor::Panel;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor GlintColor = EHudColor::Panel;

	/** Behind what is filled: shows where a bar ends. */
	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor BackColor = EHudColor::Panel;

	UPROPERTY(Config, EditAnywhere, Category = "Colour")
	EHudColor FrameColor = EHudColor::Panel;
};
