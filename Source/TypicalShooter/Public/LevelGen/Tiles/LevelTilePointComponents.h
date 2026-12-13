// Points any tile prefab may carry (LevelGenerationRules B4): where a reward container / shop offer stands and where
// wave enemies appear. The transform is the point, +X the way it faces.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LevelTilePointComponents.generated.h"

class UArrowComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API ULevelTilePointComponent : public USceneComponent
{
	GENERATED_BODY()

protected:
	virtual void OnRegister() override;
	virtual FColor GetArrowColor() const { return FColor::White; }

private:
#if WITH_EDITORONLY_DATA
	/** Shows the point in editor viewports. */
	UPROPERTY(Transient)
	TObjectPtr<UArrowComponent> Arrow;
#endif
};

/** A reward container or a shop offer stands here (a podium, an altar, a counter). */
UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelRewardPointComponent : public ULevelTilePointComponent
{
	GENERATED_BODY()

protected:
	virtual FColor GetArrowColor() const override { return FColor(255, 200, 0); }
};

/** Wave enemies appear here (a hatch, a portal). */
UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelSpawnPointComponent : public ULevelTilePointComponent
{
	GENERATED_BODY()

protected:
	virtual FColor GetArrowColor() const override { return FColor(255, 40, 40); }
};
