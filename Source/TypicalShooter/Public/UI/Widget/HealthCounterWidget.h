// HUD health counter (UMG wrapper, MVP): SHealthCounter is the view, UHealth_Presenter follows the UHealthComponent
// (IHealth_Model) of the owning player's pawn. Font, bar size and frame from the HUD style / properties.

#pragma once

#include "CoreMinimal.h"
#include "UI/Style/HudStyleSettings.h"
#include "UI/Widget/PawnHudWidget.h"
#include "HealthCounterWidget.generated.h"

class SHealthCounter;
class UHealth_Presenter;

UCLASS()
class TYPICALSHOOTER_API UHealthCounterWidget : public UPawnHudWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EHudFont FontRole = EHudFont::Counter;

	/** Bar size in screen pixels (inside the frame). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	FVector2D BarSize = FVector2D(200.f, 8.f);

	/** Frame thickness around the bar, screen pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	float BarFrame = 2.f;

	/** Fill of the bar: health fraction of the owning pawn, 0 without one. */
	TOptional<float> GetBarPercent() const;

	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void HandlePawnChanged(APawn* Pawn) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UHealth_Presenter> Presenter;

	/** Frame behind the counter; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<SHealthCounter> Counter;
};
