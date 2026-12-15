// A lamp marker in a tile prefab (BiomeSettings R4a): the level builder lights it with its kind's light from the theme.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelLampComponent.generated.h"

UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelLampComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lamp")
	ELevelLampKind Kind = ELevelLampKind::Ceiling;
};
