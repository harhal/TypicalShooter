// A mesh of an art kit placed on a grey box prefab (SlumsBiome R2): the grey geometry keeps the role's size, collision,
// points and slots, kit parts dress it.

#pragma once

#include "CoreMinimal.h"
#include "LevelKitPart.generated.h"

class UMaterialInterface;
class UStaticMesh;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelKitPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	TSoftObjectPtr<UStaticMesh> Mesh;

	/** Relative to the prefab's origin. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	FTransform Transform;

	/** Keeps the mesh's own materials under the level theme (FLevelVisualTheme::KeepMaterialTag); off = themed like the grey boxes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	bool bKeepMaterial = true;

	/** Blocks like the grey boxes; off = no collision (small details, wires). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	bool bCollision = true;
};
