// What everybody covered with NeoPlasma shares: Project Settings -> Game -> NeoPlasma. The status' own numbers are in its effect.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "NeoPlasmaSettings.generated.h"

class UMaterialInterface;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "NeoPlasma"))
class TYPICALSHOOTER_API UNeoPlasmaSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UNeoPlasmaSettings& Get() { return *GetDefault<UNeoPlasmaSettings>(); }

	/** Lies over the body of whoever is plasmed (IchorAndBomb R19). */
	UPROPERTY(Config, EditAnywhere, Category = "Plasmed")
	TSoftObjectPtr<UMaterialInterface> PlasmedOverlay;
};
