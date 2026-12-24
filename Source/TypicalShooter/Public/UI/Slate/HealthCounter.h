// Combat HUD health counter view (IHealth_View): "Health: 73 / 100" over a pixel bar, in a frame; font and colours
// from the HUD style, danger colour when low (HudColors::ForHealth). Shows what the presenter last pushed.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/Health_View.h"
#include "UI/Style/HudBar.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/SCompoundWidget.h"

class TYPICALSHOOTER_API SHealthCounter : public SCompoundWidget, public IHealth_View
{
public:
	SLATE_BEGIN_ARGS(SHealthCounter)
		: _FontRole(EHudFont::Counter), _BarSize(FVector2D::ZeroVector), _BarFrame(0.f), _PanelBrush(nullptr) {}
		SLATE_ARGUMENT(EHudFont, FontRole)
		/** Bar size in screen pixels (inside the frame). */
		SLATE_ARGUMENT(FVector2D, BarSize)
		/** Frame thickness around the bar, screen pixels. */
		SLATE_ARGUMENT(float, BarFrame)
		/** Frame behind the counter, owned by the caller (keeps its texture referenced); null = none. */
		SLATE_ARGUMENT(const FSlateBrush*, PanelBrush)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetHealth(const FHudHealth& InHealth) override;

	FText GetText() const;
	TOptional<float> GetFraction() const;
	FSlateColor GetColor() const;

private:
	FHudHealth Health;
	FHudBarStyle BarStyle;
};
