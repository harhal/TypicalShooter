// What every attack shares: Project Settings -> Game -> Shooting. A weapon's own numbers are the base stats of its receiver.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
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

	/** Property of a weapon item that is this attack parameter (ItemUpgrades R15). */
	UPROPERTY(Config, EditAnywhere, Category = "Attack", meta = (Categories = "Item.Property"))
	TMap<EAttackAttribute, FGameplayTag> ItemProperties;

	/** Component tag and weapon mesh socket of the point where projectiles start. */
	UPROPERTY(Config, EditAnywhere, Category = "Attack")
	FName MuzzleName;

	/** Projectiles of one shooter in the air at which linked weapons do not fire (ItemUpgrades R50); the weapon in hand always does. */
	UPROPERTY(Config, EditAnywhere, Category = "Attack", meta = (ClampMin = 1))
	int32 MaxLivingProjectiles = 0;
};
