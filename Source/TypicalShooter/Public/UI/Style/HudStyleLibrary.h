// The HUD style for blueprints: the palette of Project Settings (UHudStyleSettings) stays its only place.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UI/Style/HudStyleSettings.h"
#include "HudStyleLibrary.generated.h"

UCLASS()
class TYPICALSHOOTER_API UHudStyleLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "HUD Style")
	static FLinearColor GetHudColor(EHudColor Color);
};
