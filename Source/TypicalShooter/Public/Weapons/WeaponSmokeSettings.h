// Smoke of a jammed weapon (ItemUpgrades R19): Project Settings -> Game -> Weapon Smoke.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "WeaponSmokeSettings.generated.h"

class UMaterialInterface;
class UStaticMesh;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Weapon Smoke"))
class TYPICALSHOOTER_API UWeaponSmokeSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Look of one puff. The material must work with instanced meshes. */
	UPROPERTY(Config, EditAnywhere, Category = "Smoke")
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(Config, EditAnywhere, Category = "Smoke")
	TSoftObjectPtr<UMaterialInterface> Material;

	/** A puff leaves the muzzle every so often. */
	UPROPERTY(Config, EditAnywhere, Category = "Smoke", meta = (ClampMin = 0.01, Units = "s"))
	float Interval = 0.f;

	/** It grows to Size in the middle of its life and is gone at the end. */
	UPROPERTY(Config, EditAnywhere, Category = "Smoke", meta = (ClampMin = 0, Units = "s"))
	float Lifetime = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Smoke", meta = (ClampMin = 0, Units = "cm"))
	float Size = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Smoke", meta = (Units = "cm/s"))
	float RiseSpeed = 0.f;

	/** Aside, at random up to this. */
	UPROPERTY(Config, EditAnywhere, Category = "Smoke", meta = (ClampMin = 0, Units = "cm/s"))
	float DriftSpeed = 0.f;
};
