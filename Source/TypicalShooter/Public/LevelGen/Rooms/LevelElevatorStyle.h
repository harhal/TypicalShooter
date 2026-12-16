// Elevator style (BiomeSettings R6): the entrance, the main exit and the bonus elevators; the boss comes out of a bonus
// elevator and is an arena puzzle's boss follow-up (LevelRooms R14, ArenaPuzzles R4).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelElevatorStyle.generated.h"

class AEnemyCharacter;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelElevatorStyle : public ULevelRoomStyle
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator")
	TSoftClassPtr<AEnemyCharacter> BossClass;
};
