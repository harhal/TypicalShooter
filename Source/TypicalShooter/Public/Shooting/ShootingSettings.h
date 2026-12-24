// What every attack shares: Project Settings -> Game -> Shooting. A weapon's own numbers are the base stats of its receiver.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Shooting/AttackTypes.h"
#include "ShootingSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shooting"))
class TYPICALSHOOTER_API UShootingSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Value of an attack parameter that the receiver does not set; a parameter without an entry is 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Attack")
	TMap<EAttackAttribute, float> AttackDefaults;

	/** Component tag and weapon mesh socket of the point where projectiles start. */
	UPROPERTY(Config, EditAnywhere, Category = "Attack")
	FName MuzzleName;
};
