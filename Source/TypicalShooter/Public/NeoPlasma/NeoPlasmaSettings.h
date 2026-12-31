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

	/** Rings of cells disabled around a random one of a plasmed player's inventory (IchorAndBomb R21). */
	UPROPERTY(Config, EditAnywhere, Category = "Plasmed", meta = (ClampMin = 0))
	int32 PlasmedOutageRadius = 0;
};
