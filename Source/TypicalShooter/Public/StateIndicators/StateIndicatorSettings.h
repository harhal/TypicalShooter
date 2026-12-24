// The look of the state lamps: Project Settings -> Game -> State Indicators. Size and spacing of a row are set on its component.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "StateIndicatorSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "State Indicators"))
class TYPICALSHOOTER_API UStateIndicatorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	UPROPERTY(Config, EditAnywhere, Category = "Lamps")
	TSoftObjectPtr<UStaticMesh> LampMesh;

	/** A M_LevelTheme material: lamps get dynamic instances with Theme.Accent / Theme.Emissive set to their colour. */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps")
	TSoftObjectPtr<UMaterialInterface> LampMaterial;

	/** Glow of a lit lamp: emissive = palette colour x this (higher washes the colour out to white in bloom). */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps", meta = (ClampMin = 0))
	float Glow = 0.f;

	/** Brightness of a dark lamp's colour (no glow). */
	UPROPERTY(Config, EditAnywhere, Category = "Lamps", meta = (ClampMin = 0, ClampMax = 1))
	float DarkShade = 0.f;

	/** Blink interval of a Fight / Waiting row. */
	UPROPERTY(Config, EditAnywhere, Category = "Animation", meta = (ClampMin = 0.01, Units = "s"))
	float FightInterval = 1.f;

	/** A Broken row goes dark for GlitchLength at the start of every GlitchPeriod. */
	UPROPERTY(Config, EditAnywhere, Category = "Animation", meta = (ClampMin = 0.01, Units = "s"))
	float GlitchPeriod = 1.f;

	UPROPERTY(Config, EditAnywhere, Category = "Animation", meta = (ClampMin = 0, Units = "s"))
	float GlitchLength = 0.f;
};
