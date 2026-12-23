// How the states and power links of level objects look (Project Settings -> Game -> Level States, TileStates R36-R39).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "LevelStateSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Level States"))
class TYPICALSHOOTER_API ULevelStateSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const ULevelStateSettings& Get() { return *GetDefault<ULevelStateSettings>(); }

	/** An object's name with its state: {0} = the name. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText BrokenFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText SealedFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText NoPowerFormat;

	/** The bar of a power laser, stretched between its ends. */
	UPROPERTY(Config, EditAnywhere, Category = "Laser")
	TSoftObjectPtr<UStaticMesh> BeamMesh;

	UPROPERTY(Config, EditAnywhere, Category = "Laser")
	TSoftObjectPtr<UMaterialInterface> BeamMaterial;

	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 0, Units = "cm"))
	float BeamWidth = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (ClampMin = 0))
	float BeamGlow = 0.f;

	/** Where the lasers of an object without a blueprint (an arena, a puzzle, a bonus elevator) end, over its origin. */
	UPROPERTY(Config, EditAnywhere, Category = "Laser", meta = (Units = "cm"))
	float LinkHeight = 0.f;

	FVector GetLinkOffset() const { return FVector(0.f, 0.f, LinkHeight); }
};
