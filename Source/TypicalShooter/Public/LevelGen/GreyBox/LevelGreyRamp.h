// Grey box stairs of a layered level (LevelRooms R13): a slab across the lower cell, from its -X face on the floor up to
// its +X face one LayerHeight higher.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyRamp.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyRamp : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float Thickness = 40.f;

protected:
	virtual void BuildGeometry() override;
};
