// The rules of pushing and stunning common to the whole game: Project Settings -> Game -> Push and Stun.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Push/PushRules.h"
#include "PushSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Push and Stun"))
class TYPICALSHOOTER_API UPushSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	UPROPERTY(Config, EditAnywhere, Category = "Push and Stun")
	FPushRules Rules;

	/** A push at least this strong knocks what a player carries out of the hands (R18). */
	UPROPERTY(Config, EditAnywhere, Category = "Push and Stun", meta = (ClampMin = "0", Units = "cm/s"))
	float KnockOutStrength = 0.f;
};
