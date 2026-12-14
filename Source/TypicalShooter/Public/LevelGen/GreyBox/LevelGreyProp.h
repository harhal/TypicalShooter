// Grey box decor prop (Run R14): a single box standing on the floor, e.g. a crate, a pillar or a console.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyProp.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyProp : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	/** Full size, cm; the box stands on the actor's origin. Zero: no box (a prop made of kit parts only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	FVector Size = FVector(100.0);

protected:
	virtual void BuildGeometry() override;
};
