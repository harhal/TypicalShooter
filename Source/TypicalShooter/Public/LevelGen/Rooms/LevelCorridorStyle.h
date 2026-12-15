// Corridor style (BiomeSettings R6): the corridors, their stairs, lift shafts and niches.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelCorridorStyle.generated.h"

class ALevelLift;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelCorridorStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	/** Platform of a lift shaft (LevelStructures R2a); None = ALevelLift. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Corridor")
	TSoftClassPtr<ALevelLift> LiftClass;
};
