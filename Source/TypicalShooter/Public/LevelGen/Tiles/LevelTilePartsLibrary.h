// What the graphs of tile and slot object blueprints show themselves with (NoConstantsInCode R7).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelTilePartsLibrary.generated.h"

class UMaterialInterface;
class UMeshComponent;
class USceneComponent;

UCLASS()
class TYPICALSHOOTER_API ULevelTilePartsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** What hangs under Group is seen and hit as set in the blueprint, or not at all. */
	UFUNCTION(BlueprintCallable, Category = "Level Tile")
	static void ShowParts(const USceneComponent* Group, bool bShown);

	/** Mesh gets Material in all its slots, in the colours of a level theme where it has them. */
	UFUNCTION(BlueprintCallable, Category = "Level Tile")
	static void ShowMaterial(UMeshComponent* Mesh, UMaterialInterface* Material, const FLevelThemeColors& Colors);
};
