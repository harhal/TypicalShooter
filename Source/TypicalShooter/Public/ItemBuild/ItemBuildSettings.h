// The numbers items are described with - name, format, limits (ItemUpgrades R9): Project Settings -> Game -> Item Build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "ItemBuildSettings.generated.h"

/** One property an item may have. */
USTRUCT()
struct TYPICALSHOOTER_API FItemPropertyInfo
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Property", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	UPROPERTY(Config, EditAnywhere, Category = "Property")
	FText Name;

	/** How the value is written, {0} = the number: "{0}/s". */
	UPROPERTY(Config, EditAnywhere, Category = "Property")
	FText ValueFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Property", meta = (ClampMin = 0))
	int32 FractionDigits = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Property")
	float Min = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Property")
	bool bHasMax = false;

	UPROPERTY(Config, EditAnywhere, Category = "Property", meta = (EditCondition = "bHasMax"))
	float Max = 0.f;

	float Clamp(float Value) const;
	FText Format(float Value) const;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Item Build"))
class TYPICALSHOOTER_API UItemBuildSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	UPROPERTY(Config, EditAnywhere, Category = "Properties", meta = (TitleProperty = "Property"))
	TArray<FItemPropertyInfo> Properties;

	/** Null for a tag nobody described. */
	const FItemPropertyInfo* FindProperty(const FGameplayTag& Property) const;
	/** Value within the property's limits; as is for a tag nobody described. */
	float ClampValue(const FGameplayTag& Property, float Value) const;
};
