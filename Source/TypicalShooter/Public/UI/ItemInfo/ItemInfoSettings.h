// How the item panel writes what it says about an item: Project Settings -> Game -> Item Info. Colours and fonts: HUD Style.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ItemInfoSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Item Info"))
class TYPICALSHOOTER_API UItemInfoSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UItemInfoSettings& Get() { return *GetDefault<UItemInfoSettings>(); }

	/** {0} = name of the rarity, {1} = level the item was found at. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText RarityFormat;

	/** {0} = property, {1} = what is added to it. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ChangeFormat;

	/** {0} = trait the base loses. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText RemovedTraitFormat;

	/** {0} = property, {1} = its number now, {2} = the needed one. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ConditionFormat;

	/** {0} = the number now, {1} = after the move of the carried item. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ChangedNumberFormat;

	/** In place of a number or an item that is not there. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText NoValueText;

	/** Before the names of what the outputs of the item take. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText PortsText;
};
