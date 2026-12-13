// Grey box spawn hatch (LevelGenerationRules B4a): a flat frame on a cell's floor with a spawn point in the middle; the
// default spawn point tile when a tile set has none.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreySpawnHatch.generated.h"

class ULevelSpawnPointComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelGreySpawnHatch : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	ALevelGreySpawnHatch();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float HalfSize = 90.f;

protected:
	virtual void BuildGeometry() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grey Box")
	TObjectPtr<ULevelSpawnPointComponent> Point;
};
