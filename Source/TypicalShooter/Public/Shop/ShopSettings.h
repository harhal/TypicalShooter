// How junk and prices are written: Project Settings -> Game -> Shop. The prices themselves are in the shop styles.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Shop/JunkItems.h"
#include "ShopSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shop"))
class TYPICALSHOOTER_API UShopSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Short name of a junk kind in a price. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts", meta = (Categories = "Item.Kind"))
	TMap<FGameplayTag, FText> KindNames;

	/** Part of a price: {0} = units, {1} = kind. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText AmountFormat;

	/** Part of a price being paid: {0} = kind, {1} = units put in, {2} = units needed. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText ProgressFormat;

	/** Between the parts of a price. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText Separator;
};
