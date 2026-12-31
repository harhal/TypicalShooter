// Which rules of blood the game plays by: Project Settings -> Game -> Blood.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BloodSettings.generated.h"

class UBloodRules;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Blood"))
class TYPICALSHOOTER_API UBloodSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Null if the project has none. */
	static const UBloodRules* GetRules();

	UPROPERTY(Config, EditAnywhere, Category = "Blood")
	TSoftObjectPtr<UBloodRules> Rules;
};
