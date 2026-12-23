// What a level theme is laid on (Project Settings -> Game -> Level Theme): parameters of the materials, tags, the sky sphere.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelThemeSettings.generated.h"

class UStaticMesh;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level Theme"))
class TYPICALSHOOTER_API ULevelThemeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const ULevelThemeSettings& Get() { return *GetDefault<ULevelThemeSettings>(); }

	/** Vector parameters of the pieces' materials the theme's colours go to. */
	UPROPERTY(Config, EditAnywhere, Category = "Materials")
	FName BaseParameter;

	UPROPERTY(Config, EditAnywhere, Category = "Materials")
	FName AccentParameter;

	UPROPERTY(Config, EditAnywhere, Category = "Materials")
	FName EmissiveParameter;

	/** Mesh components with this tag keep their own materials and colours under a theme (SlumsBiome R1). */
	UPROPERTY(Config, EditAnywhere, Category = "Tags")
	FName KeepMaterialTag;

	/** Marks the lights the theme adds at the lamps of a tile. */
	UPROPERTY(Config, EditAnywhere, Category = "Tags")
	FName LampLightTag;

	UPROPERTY(Config, EditAnywhere, Category = "Sky")
	TSoftObjectPtr<UStaticMesh> SkyMesh;

	/** Far beyond the level. */
	UPROPERTY(Config, EditAnywhere, Category = "Sky", meta = (ClampMin = 1))
	float SkyScale = 1.f;

	/** Vector parameters of the sky material the theme's colours go to (when set). */
	UPROPERTY(Config, EditAnywhere, Category = "Sky")
	FName ZenithParameter;

	UPROPERTY(Config, EditAnywhere, Category = "Sky")
	FName HorizonParameter;
};
