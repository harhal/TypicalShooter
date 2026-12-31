// How the rows of the interaction list are written: Project Settings -> Game -> Interaction.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InteractionComponent.h"
#include "InteractionSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Interaction"))
class TYPICALSHOOTER_API UInteractionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** What the interact key does to an actor of the type. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	TMap<TEnumAsByte<EInteractionType>, FText> ActionLabels;

	/** {0} = action, {1} = name of the actor. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText RowFormat;

	/** {0} = the row as above, {1} = the actor's detail (FInteractionDetail). */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	FText DetailFormat;
};
