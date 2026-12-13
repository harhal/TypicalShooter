// Grey box wall niche (PuzzleSlots R6, R14): a wall segment, in the wall's bounds, with a recess holding a puzzle trigger
// slot. Placed like a wall (face middle on the floor, +X out of the cell it opens into); the recess opens towards -X.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyWallNiche.generated.h"

class ULevelTriggerSlotComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelGreyWallNiche : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	ALevelGreyWallNiche();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float WallThickness = 40.f;

	/** The recess: width, height; its floor is at SillHeight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	FVector2D Recess = FVector2D(120.f, 170.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float SillHeight = 50.f;

	/** The back of the recess, on the far side of the wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float BackThickness = 8.f;

	ULevelTriggerSlotComponent* GetSlot() const { return Slot; }

protected:
	virtual void BuildGeometry() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grey Box")
	TObjectPtr<ULevelTriggerSlotComponent> Slot;
};
