// Grey box wall niche with a prop (LevelStructures R1a): fills the gap the builder leaves in a corridor chamfer.
// Origin = the middle of the gap on the floor, +X into the corridor; the niche goes back along -X into the cut corner.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyNiche.generated.h"

UCLASS()
class TYPICALSHOOTER_API ALevelGreyNiche : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	/** Sets the gap's width and the depth behind it (the builder rolls them per niche, D6) and rebuilds the boxes. */
	void SetSize(float InWidth, float InDepth);

	/** Width of the gap in the chamfer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float Width = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float Depth = 80.f;

	/** Height of the opening; above it a lintel closes the gap up to the layer height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float OpeningHeight = 260.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float WallThickness = 40.f;

	/** The prop inside (a lamp, pipes, a panel): full size, standing at PropHeight against the back wall; zero = none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	FVector PropSize = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float PropHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	TSoftObjectPtr<UMaterialInterface> PropMaterial;

protected:
	virtual void BuildGeometry() override;
};
