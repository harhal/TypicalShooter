// How long the materialization circle takes and what shows it: Project Settings -> Game -> Materialization. The same for whoever appears
// or vanishes.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "MaterializationSettings.generated.h"

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Materialization"))
class TYPICALSHOOTER_API UMaterializationSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** The circle is drawn on the floor. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pass", meta = (ClampMin = "0", Units = "s"))
	float DrawTime = 0.f;

	/** It rises from the floor to the top of the body. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pass", meta = (ClampMin = "0", Units = "s"))
	float RiseTime = 0.f;

	/** It goes out above the body. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Pass", meta = (ClampMin = "0", Units = "s"))
	float FadeTime = 0.f;

	/** What every machine puts by the actor to show its pass; the actor owns it and it removes itself. None: passes are not seen. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftClassPtr<AActor> CircleClass;

	/** From the start until the circle is at the top: the body is whole, or gone. */
	float GetBodyTime() const { return DrawTime + RiseTime; }

	float GetPassTime() const { return GetBodyTime() + FadeTime; }
};
