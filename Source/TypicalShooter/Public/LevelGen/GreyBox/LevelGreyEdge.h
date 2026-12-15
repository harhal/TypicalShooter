// Grey box edge piece prefab: a wall, or a ledge with steps up and a drop nav link (LevelGeneration R2, iteration 11).
// Placed at the face middle on the lower floor, +X pointing away from the higher side.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyEdge.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyEdge : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	ALevelGreyEdge();

	/** Wall height above the lower floor; 0 = no wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float WallHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float WallThickness = 40.f;

	/** Opening in the middle of the wall (width, height); zero = a solid wall. An exit door fills it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	FVector2D Doorway = FVector2D::ZeroVector;

	/** Ledge height (higher floor above the lower one); > 0 adds steps on the lower side and a drop nav link. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float LedgeRise = 0.f;

	/** Highest step a normal jump surely clears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float MaxStepHeight = 70.f;

protected:
	virtual void BuildGeometry() override;

private:
	/** The Overlook variant: a low railing with a gap in the middle (LevelStructures R12). */
	void BuildRailing();
};
