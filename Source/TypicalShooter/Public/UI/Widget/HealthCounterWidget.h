// HUD health counter: the owning player's health, read every frame from the pawn's ASC - text
// (HealthDisplay::GetHealthText) over a pixel bar; font and colours from the HUD style, danger colour when low.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Styling/SlateTypes.h"
#include "UI/Style/HudStyleSettings.h"
#include "HealthCounterWidget.generated.h"

class STextBlock;
class UAbilitySystemComponent;

UCLASS()
class TYPICALSHOOTER_API UHealthCounterWidget : public UWidget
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

private:
	TSharedRef<SWidget> BuildBar();
	const UAbilitySystemComponent* GetPawnAsc() const;
	bool GetHealth(float& OutHealth, float& OutMax) const;
	FText GetText() const;
	FSlateColor GetColor() const;

	FProgressBarStyle BarStyle;
	FSlateBrush FrameBrush;
	/** Frame behind the counter; a property so its texture stays referenced. */
	UPROPERTY(Transient)
	FSlateBrush PanelBrush;

	TSharedPtr<STextBlock> Text;
};
