// Which input assets the code binds: Project Settings -> Game -> Game Input. Keys, slots and rebind names are in the assets.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Input/GameInputDefinitions.h"
#include "InputCoreTypes.h"
#include "GameInputSettings.generated.h"

class UInputAction;
class UInputMappingContext;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Game Input"))
class TYPICALSHOOTER_API UGameInputSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	UPROPERTY(Config, EditAnywhere, Category = "Assets")
	TMap<EGameInputAction, TSoftObjectPtr<UInputAction>> Actions;

	UPROPERTY(Config, EditAnywhere, Category = "Assets")
	TMap<EGameInputContext, TSoftObjectPtr<UInputMappingContext>> Contexts;

	/** Short key names for on-screen hints; a key without an entry shows its engine name. */
	UPROPERTY(Config, EditAnywhere, Category = "Texts")
	TMap<FKey, FText> KeyLabels;
};
