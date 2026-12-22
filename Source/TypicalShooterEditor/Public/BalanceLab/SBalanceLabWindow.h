// The balance lab's window (BalanceLab R0c-R0e): sliders of the player's aim, the setup and the fight, the damage curves
// of the edited setup and the remembered ones.

#pragma once

#include "BalanceLab/BalanceLabModel.h"
#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBalanceCurveChart;
class SBalanceKillTable;
class SVerticalBox;

class TYPICALSHOOTEREDITOR_API SBalanceLabWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBalanceLabWindow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	FBalanceLabModel& GetModel() { return Model; }

private:
	TSharedRef<SWidget> MakeSlider(const FText& Name, const FText& ToolTip, float (FBalanceLabModel::*Get)() const, void (FBalanceLabModel::*Set)(float));
	TSharedRef<SWidget> MakeSwitches();
	TSharedRef<SWidget> MakeAxisChoice();
	TSharedRef<SWidget> MakeTableHeader();
	TSharedRef<SWidget> MakeDetails();
	/** The legend: the setup's colour, name and limit; Remembered = its index, INDEX_NONE = the edited one. */
	TSharedRef<SWidget> MakeSetupRow(const FBalanceLabSetup& Setup, int32 Remembered);
	void ShowSetups();

	FBalanceLabModel Model;
	TSharedPtr<SBalanceCurveChart> Chart;
	TSharedPtr<SVerticalBox> SetupRows;
	TSharedPtr<SBalanceKillTable> Kills;
	/** Names of EBalanceAxis / EBalanceMeasure, in enum order. */
	TArray<TSharedPtr<FString>> AxisNames;
	TArray<TSharedPtr<FString>> MeasureNames;
};
