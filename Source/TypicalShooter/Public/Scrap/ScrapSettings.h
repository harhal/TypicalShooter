// How much scrap may lie on a level: Project Settings -> Game -> Scrap.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ScrapSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Scrap"))
class TYPICALSHOOTER_API UScrapSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** One more, and the oldest pile goes away. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0"))
	int32 MaxPiles = 0;

	/** No floor this far under the robot: it leaves nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float FloorReach = 0.f;
};
