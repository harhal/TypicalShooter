// Grey box corridor floor stripe (LevelRooms R22): a thin bar from the cell's centre to its face along +X, without
// collision; a door stripe also lays a bar across, just before the door.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyStripe.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyStripe : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float Width = 30.f;

	/** Above the floor, so it does not flicker with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float Height = 2.f;

	/** Length of the bar across the stripe's end (a door mark); 0 = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float CrossLength = 0.f;

	/** The cross bar stands this far before the face (the wall and the door are there). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float CrossInset = 70.f;

protected:
	virtual void BuildGeometry() override;
};
