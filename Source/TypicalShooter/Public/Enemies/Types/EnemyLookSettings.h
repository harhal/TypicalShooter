// The grey box look shared by all enemies: Project Settings -> Game -> Enemy Look. Its primitive meshes and glowing material
// build the types' parts (UEnemyLookComponent) and their signs: weak spot markers, telegraphs, beams.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/EnemyLook.h"
#include "Engine/DeveloperSettings.h"
#include "EnemyLookSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Enemy Look"))
class TYPICALSHOOTER_API UEnemyLookSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Tinted with the theme's accent / emissive parameters. */
	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	TSoftObjectPtr<UMaterialInterface> Material;

	/** Mesh of every part shape, any size: parts are scaled by the mesh's bounds. */
	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	TMap<EEnemyLookShape, TSoftObjectPtr<UStaticMesh>> ShapeMeshes;

	/** Emissive strength of a telegraph marker at the start and at the end of the telegraph. */
	UPROPERTY(Config, EditAnywhere, Category = "Signs", meta = (ClampMin = "0"))
	float TelegraphGlow = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Signs", meta = (ClampMin = "0"))
	float TelegraphEndGlow = 0.f;

	/** Emissive strength of a beam (the hacker's channel, the buffer's link). */
	UPROPERTY(Config, EditAnywhere, Category = "Signs", meta = (ClampMin = "0"))
	float BeamGlow = 0.f;
};
