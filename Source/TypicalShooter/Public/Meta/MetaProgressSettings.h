// Where the progress between runs is saved: Project Settings -> Game -> Meta Progress.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MetaProgressSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Meta Progress"))
class TYPICALSHOOTER_API UMetaProgressSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Save slot. */
	UPROPERTY(Config, EditAnywhere, Category = "Save")
	FString SlotName;
};
