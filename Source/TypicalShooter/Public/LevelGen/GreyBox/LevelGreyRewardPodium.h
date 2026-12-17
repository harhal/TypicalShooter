// Grey box reward podium (LevelGenerationRules B4a): a low block on a cell's floor with a reward point on top - the grey
// reward point tile.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGreyRewardPodium.generated.h"

class ULevelPowerLampsComponent;
class ULevelRewardPointComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelGreyRewardPodium : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	ALevelGreyRewardPodium();

	/** The podium's height; the reward point is on its top (set in the constructor: points are read from the class). */
	static constexpr double Height = 30.0;
	/** The lamps of what powers this reward (TileStates R38b). */
	static constexpr double LampHeight = 220.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	float HalfSize = 80.f;

protected:
	virtual void BuildGeometry() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Grey Box")
	TObjectPtr<ULevelRewardPointComponent> Point;

	UPROPERTY(VisibleAnywhere, Category = "Grey Box")
	TObjectPtr<ULevelPowerLampsComponent> PowerLamps;
};
