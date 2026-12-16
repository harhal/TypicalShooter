// Grey box chamfer with a niche in its middle (BiomeSettings R20): a variant of the Chamfer tile. A slot on the niche's sill
// takes any puzzle trigger or a mechanism. The niche keeps its size whatever the chamfer's length and is shallow enough for
// the shortest one; a chamfer too short for it, or over a ramp (two layers), stays plain.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGreyChamferNiche.generated.h"

class ULevelSlotComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelGreyChamferNiche : public ALevelGreyChamfer
{
	GENERATED_BODY()

public:
	ALevelGreyChamferNiche();

	/** The opening, cm: its width, its bottom (the sill the object stands on) and its top. */
	static constexpr double Width = 160.0;
	static constexpr double Sill = 40.0;
	static constexpr double Top = 260.0;
	/** How far the niche goes behind the chamfer's middle plane. */
	static constexpr double Depth = 50.0;
	/** The niche's thin walls, hidden in the cut corner. */
	static constexpr double CheekThickness = 10.0;
	static constexpr double BackThickness = 4.0;

protected:
	virtual void BuildGeometry() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grey Box")
	TObjectPtr<ULevelSlotComponent> Slot;
};
