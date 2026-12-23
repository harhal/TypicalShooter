#include "BalanceLab/SBalanceLabWindow.h"

#include "BalanceLab/BalanceCsv.h"
#include "BalanceLab/BalanceLabLookSettings.h"
#include "BalanceLab/SBalanceCurveChart.h"
#include "BalanceLab/SBalanceKillTable.h"
#include "BalanceLab/SBalanceSetupPanel.h"
#include "EditorLook/EditorLook.h"
#include "HAL/PlatformProcess.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "UI/Style/HudStyle.h"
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

void SBalanceLabWindow::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SSplitter)
		+ SSplitter::Slot().Value(UBalanceLabLookSettings::Get().SetupsShare)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Normal, EEditorSpace::Normal, EEditorSpace::Tiny))
			[
				MakeSlider(BalanceText::Get(EBalanceText::Accuracy), BalanceText::Get(EBalanceText::AccuracyTip),
					&FBalanceLabModel::GetAccuracy, &FBalanceLabModel::SetAccuracy)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Tiny))
			[
				MakeSlider(BalanceText::Get(EBalanceText::Headshots), BalanceText::Get(EBalanceText::HeadshotsTip),
					&FBalanceLabModel::GetHeadShare, &FBalanceLabModel::SetHeadShare)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Tiny))
			[
				MakeSlider(BalanceText::Get(EBalanceText::EnemyAccuracy), BalanceText::Get(EBalanceText::EnemyAccuracyTip),
					&FBalanceLabModel::GetEnemyAccuracy, &FBalanceLabModel::SetEnemyAccuracy)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Small, EEditorSpace::Normal, EEditorSpace::Normal))
			[
				MakeSwitches()
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SBalanceSetupPanel, Model)
			]
		]
		+ SSplitter::Slot().Value(1.f - UBalanceLabLookSettings::Get().SetupsShare)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Wide, EEditorSpace::Normal, EEditorSpace::Wide, EEditorSpace::None))
			[
				SAssignNew(SetupRows, SVerticalBox)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Wide, EEditorSpace::Small))
			[
				MakeAxisChoice()
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(EditorLook::Padding(EEditorSpace::Small))
			[
				SAssignNew(Chart, SBalanceCurveChart)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Wide, EEditorSpace::Normal, EEditorSpace::Wide, EEditorSpace::Small))
			[
				MakeTableHeader()
			]
			+ SVerticalBox::Slot().AutoHeight().MaxHeight(UBalanceLabLookSettings::Get().KillTableHeight).Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::None, EEditorSpace::Small, EEditorSpace::Normal))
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
			SNew(SBox).WidthOverride(UBalanceLabLookSettings::Get().SliderNameWidth)[SNew(STextBlock).Text(Name)]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::None))
		[
			SNew(SSlider)
			.Value_Lambda([this, Get] { return (Model.*Get)(); })
			.OnValueChanged_Lambda([this, Set](const float Value) { (Model.*Set)(FMath::GridSnap(Value, UBalanceLabLookSettings::Get().SliderStep)); })
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(UBalanceLabLookSettings::Get().SliderValueWidth).HAlign(HAlign_Right)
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
				SNew(STextBlock).Text(BalanceText::Get(EBalanceText::Grenade))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Medium, EEditorSpace::None))
		[
			SNew(SBox).WidthOverride(UBalanceLabLookSettings::Get().NumberWidth).ToolTipText(BalanceText::Get(EBalanceText::GrenadeTargetsTip))
			[
				SNew(SSpinBox<int32>).MinValue(1).MaxValue(UBalanceLabLookSettings::Get().MaxGrenadeTargets)
				.Value_Lambda([this] { return Model.GetGrenadeTargets(); })
				.OnValueChanged_Lambda([this](const int32 Count) { Model.SetGrenadeTargets(Count); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Wide, EEditorSpace::None))
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([this] { return Model.GetCurrent().bUseShield ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](const ECheckBoxState State) { Model.SetUseShield(State == ECheckBoxState::Checked); })
			[
				SNew(STextBlock).Text(BalanceText::Get(EBalanceText::Shield))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right)
		[
			SNew(SButton)
			.Text(BalanceText::Get(EBalanceText::Remember))
			.ToolTipText(BalanceText::Get(EBalanceText::RememberTip))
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
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::None))
		[
			SNew(STextBlock).Text(BalanceText::Get(EBalanceText::By))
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
				return FText::Format(BalanceText::Get(EBalanceText::TableTitle), Model.GetPreset().EnemyLevel);
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Huge, EEditorSpace::None, EEditorSpace::Small, EEditorSpace::None))
		[
			SNew(STextBlock).Text(BalanceText::Get(EBalanceText::Pellets))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(UBalanceLabLookSettings::Get().NumberWidth)
			[
				SNew(SSpinBox<int32>).MinValue(0).MaxValue(UBalanceLabLookSettings::Get().MaxPellets)
				.Value_Lambda([this] { return Model.GetPellets(); })
				.OnValueChanged_Lambda([this](const int32 Count) { Model.SetPellets(Count); })
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).HAlign(HAlign_Right)
		[
			SNew(SButton)
			.Text(BalanceText::Get(EBalanceText::SaveCsv))
			.ToolTipText(BalanceText::Get(EBalanceText::SaveCsvTip))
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
	const UBalanceLabLookSettings& Look = UBalanceLabLookSettings::Get();
	const bool bEdited = Remembered == INDEX_NONE;
	const FSlateFontInfo Font = (bEdited ? Look.EditedFont : Look.RememberedFont).Get();
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::None, EEditorSpace::None, EEditorSpace::Normal, EEditorSpace::None))
		[
			SNew(SBox).WidthOverride(Look.SwatchSize.X).HeightOverride(Look.SwatchSize.Y)
			[
				SNew(SImage).Image(HudStyle::WhiteBrush()).ColorAndOpacity(BalanceChartColors::Get(Setup.Slot))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(Font).Text(FText::Format(BalanceText::Get(EBalanceText::SetupRow), Setup.Name, Setup.Summary))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::None))
		[
			SNew(SButton)
			.Visibility(bEdited ? EVisibility::Collapsed : EVisibility::Visible)
			.Text(BalanceText::Get(EBalanceText::Forget))
			.OnClicked_Lambda([this, Remembered] { Model.Forget(Remembered); return FReply::Handled(); })
		];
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
	Chart->SetData({ MoveTemp(Setups), BalanceAxes::Get(Model.GetAxis()), Model.GetMeasure() == EBalanceMeasure::Damage, Model.GetSpread() });
}
