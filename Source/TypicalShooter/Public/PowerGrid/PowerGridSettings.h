// What the power sources and receivers show and how their status is polled: Project Settings -> Game -> Power Grid.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PowerGrid/PowerGridFragment.h"
#include "PowerGridSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Power Grid"))
class TYPICALSHOOTER_API UPowerGridSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** What an empty source lacks, by its refill kind. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	TMap<EPowerSourceRefill, FText> LackTexts;

	/** The slot rows are updated this long after a cooldown ends, so that it reads as over. */
	UPROPERTY(Config, EditAnywhere, Category = "Timing", meta = (ClampMin = "0", Units = "s"))
	float CooldownEndDelay = 0.f;
};
