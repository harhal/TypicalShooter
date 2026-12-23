// How the receiver curses read in the item info: Project Settings -> Game -> Curses. Their numbers are set on the curse itself
// (loot template, item).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PowerGrid/ReceiverSlots.h"
#include "CurseSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Curses"))
class TYPICALSHOOTER_API UCurseSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Name of a cursed receiver's curse, and what it does on a receiver of a type (no entry: it cannot be on the type). */
	UPROPERTY(Config, EditAnywhere, Category = "Knockback")
	FText KnockbackName;

	UPROPERTY(Config, EditAnywhere, Category = "Knockback")
	TMap<EReceiverSlot, FText> KnockbackDescriptions;

	UPROPERTY(Config, EditAnywhere, Category = "Sticky")
	FText StickyName;

	UPROPERTY(Config, EditAnywhere, Category = "Sticky")
	TMap<EReceiverSlot, FText> StickyDescriptions;
};
