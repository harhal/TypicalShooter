// The pile of scrap every robot leaves, and how many may lie on a level: Project Settings -> Game -> Scrap.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ScrapSettings.generated.h"

class AScrapPile;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Scrap"))
class TYPICALSHOOTER_API UScrapSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** The same for every robot. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap")
	TSoftClassPtr<AScrapPile> PileClass;

	/** One more, and the oldest pile goes away. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0"))
	int32 MaxPiles = 0;

	/** No floor this far under the robot: it leaves nothing. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float FloorReach = 0.f;

	/** Scrap that falls this close to a pile goes into it. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float MergeDistance = 0.f;

	/** What does not fit the piles there makes a new one: where it fell if no pile lies closer than this. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float FreeDistance = 0.f;

	/** Otherwise it goes this far aside. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float ScatterDistance = 0.f;

	/** Where a robot falls over there must be this much floor without a wall around its pile, or it slides back towards where it stood. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float Room = 0.f;

	/** Floor higher or lower than this is another floor. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float StepHeight = 0.f;

	/** At how many places between where it stood and where it falls room is looked for. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "1"))
	int32 RoomTries = 0;

	/** In how many directions around a place for it is looked for. */
	UPROPERTY(Config, EditAnywhere, Category = "Scrap", meta = (ClampMin = "1"))
	int32 ScatterTries = 0;
};
