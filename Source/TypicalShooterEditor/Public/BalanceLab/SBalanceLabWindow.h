// The balance lab's window (BalanceLab R0c): sliders of the player's aim, the setup and the fight, the damage curve.

#pragma once

#include "BalanceLab/BalanceLabModel.h"
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBalanceCurveChart;

class TYPICALSHOOTEREDITOR_API SBalanceLabWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceLabWindow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	FBalanceLabModel& GetModel() { return Model; }

private:
	TSharedRef<SWidget> MakeSlider(const FText& Name, const FText& ToolTip, float (FBalanceLabModel::*Get)() const, void (FBalanceLabModel::*Set)(float));
	TSharedRef<SWidget> MakeDetails();
	void ShowCurve();

	FBalanceLabModel Model;
	TSharedPtr<SBalanceCurveChart> Chart;
};

namespace BalanceLabTab
{
	/** The tab and its entry in the Tools menu. */
	void Register();
	void Unregister();
	TYPICALSHOOTEREDITOR_API void Open();
}
