#include "BalanceLab/SBalanceLabWindow.h"

#include "BalanceLab/BalanceCsv.h"
#include "BalanceLab/SBalanceCurveChart.h"
#include "BalanceLab/SBalanceKillTable.h"
#include "HAL/PlatformProcess.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Input/STextComboBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

void SBalanceLabWindow::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SSplitter)
		+ SSplitter::Slot().Value(0.35f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 8.f, 8.f, 2.f)
			[
				MakeSlider(LOCTEXT("Accuracy", "Accuracy"), LOCTEXT("AccuracyTip", "Share of the player's projectiles that hit"),
					&FBalanceLabModel::GetAccuracy, &FBalanceLabModel::SetAccuracy)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 2.f)
			[
				MakeSlider(LOCTEXT("Headshots", "Headshots"), LOCTEXT("HeadshotsTip", "Share of those hits that land in the head"),
					&FBalanceLabModel::GetHeadShare, &FBalanceLabModel::SetHeadShare)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 2.f)
			[
				MakeSlider(LOCTEXT("EnemyAccuracy", "Enemy accuracy"), LOCTEXT("EnemyAccuracyTip", "Share of the enemies' hits that reach the player"),
					&FBalanceLabModel::GetEnemyAccuracy, &FBalanceLabModel::SetEnemyAccuracy)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f, 8.f, 8.f)
			[
				MakeSwitches()
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				MakeDetails()
			]
		]
		+ SSplitter::Slot().Value(0.65f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 8.f, 12.f, 0.f)
			[
				SAssignNew(SetupRows, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 4.f)
			[
				MakeAxisChoice()
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(4.f)
			[
				SAssignNew(Chart, SBalanceCurveChart)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 8.f, 12.f, 4.f)
			[
				MakeTableHeader()
			]
			+ SVerticalBox::Slot().AutoHeight().MaxHeight(260.f).Padding(4.f, 0.f, 4.f, 8.f)
			[
				SAssignNew(Kills, SBalanceKillTable)
			]
		]
	];
	Model.GetChangedDelegate().AddSP(this, &SBalanceLabWindow::ShowSetups);
	ShowSetups();
}

TSharedRef<SWidget> SBalanceLabWindow::MakeSlider(const FText& Name, const FText& ToolTip, float (FBalanceLabModel::*Get)() const,
	void (FBalanceLabModel::*Set)(float))
{
	return SNew(SHorizontalBox)
		.ToolTipText(ToolTip)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(100.f)[SNew(STextBlock).Text(Name)]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(4.f, 0.f)
		[
			SNew(SSlider)
			.Value_Lambda([this, Get] { return (Model.*Get)(); })
			// Whole percents: a drag recalculates only when the shown number changes.
			.OnValueChanged_Lambda([this, Set](const float Value) { (Model.*Set)(FMath::RoundToFloat(Value * 100.f) / 100.f); })
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(40.f).HAlign(HAlign_Right)
			[
				SNew(STextBlock).Text_Lambda([this, Get] { return FText::AsPercent((Model.*Get)()); })
			]
		];
}

TSharedRef<SWidget> SBalanceLabWindow::MakeSwitches()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this] { return Model.GetCurrent().bUseGrenade ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](const ECheckBoxState State) { Model.SetUseGrenade(State == ECheckBoxState::Checked); })
			[
				SNew(STextBlock).Text(LOCTEXT("Grenade", "Grenade"))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6.f, 0.f)
		[
			SNew(SBox).WidthOverride(50.f).ToolTipText(LOCTEXT("GrenadeTargetsTip", "Enemies one grenade catches"))
			[
				SNew(SSpinBox<int32>).MinValue(1).MaxValue(12)
				.Value_Lambda([this] { return Model.GetGrenadeTargets(); })
				.OnValueChanged_Lambda([this](const int32 Count) { Model.SetGrenadeTargets(Count); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f)
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this] { return Model.GetCurrent().bUseShield ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](const ECheckBoxState State) { Model.SetUseShield(State == ECheckBoxState::Checked); })
			[
				SNew(STextBlock).Text(LOCTEXT("Shield", "Shield"))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right)
		[
			SNew(SButton)
			.Text(LOCTEXT("Remember", "Remember setup"))
			.ToolTipText(LOCTEXT("RememberTip", "Keeps this setup on the chart to compare the next changes with; named by its Note. The fight and the aim stay common."))
			.IsEnabled_Lambda([this] { return Model.CanRemember(); })
			.OnClicked_Lambda([this] { Model.Remember(); return FReply::Handled(); })
		];
}

TSharedRef<SWidget> SBalanceLabWindow::MakeAxisChoice()
{
	for (int32 Index = 0; Index < static_cast<int32>(EBalanceAxis::Num); ++Index)
	{
		AxisNames.Add(MakeShared<FString>(BalanceAxes::Get(static_cast<EBalanceAxis>(Index)).Name.ToString()));
	}
	for (int32 Index = 0; Index < static_cast<int32>(EBalanceMeasure::Num); ++Index)
	{
		MeasureNames.Add(MakeShared<FString>(BalanceAxes::GetName(static_cast<EBalanceMeasure>(Index)).ToString()));
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(STextComboBox).OptionsSource(&MeasureNames).InitiallySelectedItem(MeasureNames[static_cast<int32>(Model.GetMeasure())])
			.OnSelectionChanged_Lambda([this](const TSharedPtr<FString> Name, ESelectInfo::Type) { Model.SetMeasure(static_cast<EBalanceMeasure>(MeasureNames.Find(Name))); })
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("By", "by"))
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(STextComboBox).OptionsSource(&AxisNames).InitiallySelectedItem(AxisNames[static_cast<int32>(Model.GetAxis())])
			.OnSelectionChanged_Lambda([this](const TSharedPtr<FString> Name, ESelectInfo::Type) { Model.SetAxis(static_cast<EBalanceAxis>(AxisNames.Find(Name))); })
		];
}

TSharedRef<SWidget> SBalanceLabWindow::MakeTableHeader()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text_Lambda([this]
			{
				return FText::Format(LOCTEXT("TableTitle", "Current setup against every enemy at level {0}, every shot hitting"), Model.GetPreset().EnemyLevel);
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 4.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Pellets", "Pellets that hit (0 = all)"))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(50.f)
			[
				SNew(SSpinBox<int32>).MinValue(0).MaxValue(20)
				.Value_Lambda([this] { return Model.GetPellets(); })
				.OnValueChanged_Lambda([this](const int32 Count) { Model.SetPellets(Count); })
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right)
		[
			SNew(SButton)
			.Text(LOCTEXT("SaveCsv", "Save CSV"))
			.ToolTipText(LOCTEXT("SaveCsvTip", "Writes the curves and the table into Saved/BalanceLab and opens the folder"))
			.OnClicked_Lambda([this]
			{
				if (const FString Folder = BalanceCsv::Save(Model); !Folder.IsEmpty())
				{
					FPlatformProcess::ExploreFolder(*Folder);
				}
				return FReply::Handled();
			})
		];
}

TSharedRef<SWidget> SBalanceLabWindow::MakeSetupRow(const FBalanceLabSetup& Setup, const int32 Remembered)
{
	const bool bEdited = Remembered == INDEX_NONE;
	const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(bEdited ? "Bold" : "Regular", bEdited ? 14 : 11);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SBox).WidthOverride(14.f).HeightOverride(4.f)
			[
				SNew(SImage).Image(FAppStyle::GetBrush("WhiteBrush")).ColorAndOpacity(BalanceChartColors::Get(Setup.Slot))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Font).Text(FText::Format(LOCTEXT("SetupRow", "{0}: {1}"), Setup.Name, Setup.Summary))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f)
		[
			SNew(SButton)
			.Visibility(bEdited ? EVisibility::Collapsed : EVisibility::Visible)
			.Text(LOCTEXT("Forget", "Remove"))
			.OnClicked_Lambda([this, Remembered] { Model.Forget(Remembered); return FReply::Handled(); })
		];
}

TSharedRef<SWidget> SBalanceLabWindow::MakeDetails()
{
	FDetailsViewArgs Args;
	Args.bAllowSearch = false;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	const TSharedRef<IDetailsView> Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	Details->SetObject(&Model.GetPreset());
	Details->OnFinishedChangingProperties().AddSPLambda(this, [this](const FPropertyChangedEvent&) { Model.Recalculate(); });
	return Details;
}

void SBalanceLabWindow::ShowSetups()
{
	TArray<FBalanceLabSetup> Setups = { Model.GetCurrent() };
	Setups.Append(Model.GetRemembered());
	SetupRows->ClearChildren();
	for (int32 Index = 0; Index < Setups.Num(); ++Index)
	{
		SetupRows->AddSlot().AutoHeight().Padding(0.f, 1.f)[MakeSetupRow(Setups[Index], Index == 0 ? INDEX_NONE : Index - 1)];
	}
	Kills->SetRows(Model.GetKills());
	Chart->SetData({ MoveTemp(Setups), BalanceAxes::Get(Model.GetAxis()), Model.GetMeasure() == EBalanceMeasure::Damage });
}

#undef LOCTEXT_NAMESPACE
