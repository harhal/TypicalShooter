// Combat HUD heat bars view (ISlotHeat_View, ItemUpgrades R40): a row per slot - name, state, pixel bar of the heat. A jammed
// slot shows the window of the overheat as a mark on its bar (R20a) that lights up while a press hits it. Between pushes the bars
// cool by themselves, by the clock given, so nothing is pushed every frame.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/SlotHeat_View.h"
#include "UI/Style/HudBar.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

class TYPICALSHOOTER_API SSlotHeatBars : public SCompoundWidget, public ISlotHeat_View
{
public:
	SLATE_BEGIN_ARGS(SSlotHeatBars) : _FontRole(EHudFont::Small), _BarSize(FVector2D::ZeroVector) {}
		SLATE_ARGUMENT(EHudFont, FontRole)
		/** Bar size in screen pixels (inside the frame). */
		SLATE_ARGUMENT(FVector2D, BarSize)
		/** Seconds of the game: a paused game does not cool. */
		SLATE_ARGUMENT(TFunction<double()>, Clock)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetHeats(const TArray<FHudSlotHeat>& InHeats) override;

	/** What the rows show at this moment. */
	int32 GetRowCount() const { return Heats.Num(); }
	float GetFraction(int32 Row) const;
	FText GetStatusText(int32 Row) const;
	FSlateColor GetNameColor(int32 Row) const;
	FSlateColor GetBarColor(int32 Row) const;
	EVisibility GetBarVisibility(int32 Row) const;
	EVisibility GetMarkVisibility(int32 Row) const;
	FSlateColor GetMarkColor(int32 Row) const;

private:
	TSharedRef<SWidget> BuildRow(int32 Row);
	TSharedRef<SWidget> BuildMark(int32 Row);
	FMargin GetMarkPadding(int32 Row) const;
	FOptionalSize GetMarkWidth(int32 Row) const;
	/** An empty one for a row that is gone. */
	const FHudSlotHeat& Find(int32 Row) const;
	/** Seconds since the push. */
	float GetElapsed() const;

	TArray<FHudSlotHeat> Heats;
	double PushTime = 0.0;
	TFunction<double()> Clock;
	EHudFont FontRole = EHudFont::Small;
	FVector2D BarSize = FVector2D::ZeroVector;
	FHudBarStyle BarStyle;
	TSharedPtr<SVerticalBox> Rows;
};
