// A row of lamps on a level object (StateIndicators R4): shows an EStateIndicator pattern in its palette colour, or the
// progress of an arena puzzle (R3a: any number of lamps, each with its own blink). Not
// replicated: the owner sets the state from its own replicated properties on every machine. Ticks only while the row
// changes over time.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "StateIndicators/StateIndicatorPattern.h"
#include "StateIndicatorComponent.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(ClassGroup = (Level), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UStateIndicatorComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UStateIndicatorComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, Category = "Indicator")
	TObjectPtr<UStaticMesh> LampMesh;

	/** A M_LevelTheme material: lamps get dynamic instances with Theme.Accent / Theme.Emissive set to their colour. */
	UPROPERTY(EditAnywhere, Category = "Indicator")
	TSoftObjectPtr<UMaterialInterface> LampMaterial;

	/** Distance between lamp centres, along the component's Y. */
	UPROPERTY(EditAnywhere, Category = "Indicator", meta = (ClampMin = 0, Units = "cm"))
	float LampSpacing = 40.f;

	/** Lamp size (cube scale). */
	UPROPERTY(EditAnywhere, Category = "Indicator")
	FVector LampScale = FVector(0.2f);

	/** Glow of a lit lamp: emissive = palette colour x this (higher washes the colour out to white in bloom). */
	UPROPERTY(EditAnywhere, Category = "Indicator", meta = (ClampMin = 0))
	float Glow = 1.5f;

	/** Brightness of a dark lamp's colour (no glow). */
	UPROPERTY(EditAnywhere, Category = "Indicator", meta = (ClampMin = 0, ClampMax = 1))
	float DarkShade = 0.12f;

	UFUNCTION(BlueprintCallable, Category = "Indicator")
	void SetState(EStateIndicator InState);

	UFUNCTION(BlueprintPure, Category = "Indicator")
	EStateIndicator GetState() const { return State; }

	/**
	 * Progress mode (R3a): a lamp per state, blinking ones with their own interval, in the interactive colour. Call
	 * again as the intervals change; SetState leaves the mode.
	 */
	void SetProgress(TConstArrayView<EArenaLampState> States, TConstArrayView<float> Intervals);
	bool IsShowingProgress() const { return bProgress; }

	/** Lamps of the row shown now (hidden spare lamps not counted). */
	int32 GetVisibleLampCount() const;
	bool IsLampLit(int32 Index) const;
	/** The palette colour of lit lamps. */
	FLinearColor GetLampColor() const;
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetLamps() const { return Lamps; }

protected:
	virtual void BeginPlay() override;

private:
	/** Adds lamps up to Count, places them and hides the spare ones. */
	void BuildLamps(int32 Count);
	/** Lights / darkens every lamp for the current time; enables the tick while the row is animated. */
	void UpdateLamps();
	void ApplyLamp(int32 Index, bool bLit);
	bool IsLitAt(int32 Index, float Time) const;
	/** Whether the row changes over time (blinking / glitching lamps). */
	bool IsAnimated() const;
	float GetTime() const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Lamps;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> LampMaterials;

	TArray<bool> LampLit;

	bool bProgress = false;
	TArray<EArenaLampState> ProgressStates;
	TArray<float> ProgressIntervals;

	UPROPERTY(EditAnywhere, Category = "Indicator")
	EStateIndicator State = EStateIndicator::Hidden;
};
