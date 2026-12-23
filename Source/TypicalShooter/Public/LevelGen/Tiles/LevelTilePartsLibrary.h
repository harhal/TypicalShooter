// LevelTileParts for the graphs of tile blueprints (NoConstantsInCode R7).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LevelTilePartsLibrary.generated.h"

class USceneComponent;

UCLASS()
class TYPICALSHOOTER_API ULevelTilePartsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** What hangs under Group is seen and hit as set in the blueprint, or not at all. */
	UFUNCTION(BlueprintCallable, Category = "Level Tile")
	static void ShowParts(const USceneComponent* Group, bool bShown);
};
