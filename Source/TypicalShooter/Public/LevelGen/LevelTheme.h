// Level theme (BiomeSettings R4): the look a biome gives its whole level — one master material with the theme's colours,
// the sky, the light of each lamp kind, the door. Rooms lay their styles' material overrides over it.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelTheme.generated.h"

class ALevelDoor;
class UMaterialInterface;

/** Kinds of lamps a tile prefab places (ULevelLampComponent); the theme gives each its light. */
UENUM(BlueprintType)
enum class ELevelLampKind : uint8
{
	Ceiling,
	Wall,
	/** Light from a vent or from the space behind a niche. */
	Backrooms,
};

/** The light of one lamp kind. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelLampLight
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps")
	ELevelLampKind Kind = ELevelLampKind::Ceiling;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps")
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps", meta = (ClampMin = 0, Units = "Lumens"))
	float Intensity = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps", meta = (ClampMin = 0, Units = "cm"))
	float AttenuationRadius = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps")
	bool bCastShadows = false;
};

/** The level's sky. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelSkySettings
{
	GENERATED_BODY()

	/** On the level's sky sphere; none = the map's own sky. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky")
	TSoftObjectPtr<UMaterialInterface> SkyMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky", meta = (InlineEditConditionToggle))
	bool bZenithColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky", meta = (EditCondition = "bZenithColor"))
	FLinearColor ZenithColor = FLinearColor(0.05f, 0.05f, 0.08f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky", meta = (InlineEditConditionToggle))
	bool bHorizonColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky", meta = (EditCondition = "bHorizonColor"))
	FLinearColor HorizonColor = FLinearColor(0.2f, 0.1f, 0.1f);
};

namespace LevelThemeSky
{
	/** Vector parameters of the sky material the theme's colours go to (when set). */
	inline const FName ZenithColorName(TEXT("ZenithColor"));
	inline const FName HorizonColorName(TEXT("HorizonColor"));
}

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelTheme : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The master material of the level's pieces (a tile role without a style override, meshes without LevelTheme.Keep);
	 *  none = the pieces keep their own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UMaterialInterface> ThemeMaterial;

	/** Handed to the pieces' materials as Theme.* parameters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	FLevelThemeColors Colors;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sky")
	FLevelSkySettings Sky;

	/** Tint of the level's directional light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps", meta = (InlineEditConditionToggle))
	bool bLightTint = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps", meta = (EditCondition = "bLightTint"))
	FLinearColor LightTint = FLinearColor::White;

	/** Light of each lamp kind; a kind without an entry gives no light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamps")
	TArray<FLevelLampLight> Lamps;

	/** The level's doors; None = ALevelDoor. Every ALevelDoor plays every ELevelDoorState. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Doors")
	TSoftClassPtr<ALevelDoor> DoorClass;

#if WITH_EDITOR
	/** LevelTileValidation::CheckTheme (LevelTiles R6). */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
