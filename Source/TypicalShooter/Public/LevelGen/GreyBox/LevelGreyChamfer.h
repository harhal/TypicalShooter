// Grey box chamfer wall of a corridor cell (LevelStructures R1, R2): origin = the wall's middle on the floor, +X into the
// corridor; 100 cm long along Y and one layer high at scale 1 (the builder scales it to the chamfer's length and layers).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyChamfer.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyChamfer : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float WallThickness = 40.f;

protected:
	virtual void BuildGeometry() override;
};
