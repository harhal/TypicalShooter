// Combat HUD power sources view (IPowerSources_View, power sources R13): a row per source - its name, a status text
// (charges "2/3", "REFILL" or what it lacks: "NO HEALTH" / "NO BATTERIES" / "NO SOULS") and a pixel bar coloured by
// state (HudColors::ForPowerSource). Rows are rebuilt when the number of sources changes; between pushes a refill's
// fill grows by its FillRate on its own, so the presenter does not have to push every frame.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/PowerSources_View.h"
#include "UI/Style/HudBar.h"
#include "UI/Style/HudStyleSettings.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

class TYPICALSHOOTER_API SPowerSourceList : public SCompoundWidget, public IPowerSources_View
{
public:
	SLATE_BEGIN_ARGS(SPowerSourceList) : _FontRole(EHudFont::Small), _BarSize(FVector2D::ZeroVector) {}
		/** Font of the row texts. */
		SLATE_ARGUMENT(EHudFont, FontRole)
		/** Bar size in screen pixels. */
		SLATE_ARGUMENT(FVector2D, BarSize)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual void SetSources(const TArray<FPowerSourceStatus>& Sources) override;

	int32 GetRowCount() const { return Shown.Num(); }
	/** Status text of row Index: "2/3", "REFILL" or the lack. */
	FText GetStatusText(int32 Index) const;
	FText GetName(int32 Index) const;
	/** Fill shown at Now (FPlatformTime::Seconds): the pushed fill advanced by its rate, clamped to 1. */
	float GetDisplayedFraction(int32 Index, double Now) const;
	FSlateColor GetColor(int32 Index) const;

	/** Status text of a source: "2/3" while it works, "REFILL" while refilling, its lack while waiting. */
	static FText MakeStatusText(const FPowerSourceStatus& Status);

private:
	void RebuildRows();
	TSharedRef<SWidget> BuildRow(int32 Index);
	const FPowerSourceStatus* Find(int32 Index) const;

	TArray<FPowerSourceStatus> Shown;
	double PushTime = 0.0;
	TSharedPtr<SVerticalBox> Rows;
	FHudBarStyle BarStyle;
	EHudFont FontRole = EHudFont::Small;
	FVector2D BarSize = FVector2D::ZeroVector;
};
