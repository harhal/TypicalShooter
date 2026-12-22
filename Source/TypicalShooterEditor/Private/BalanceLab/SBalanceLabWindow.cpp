#include "BalanceLab/SBalanceLabWindow.h"

#include "BalanceLab/SBalanceCurveChart.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/IConsoleManager.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSlider.h"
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
				SNew(STextBlock).ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.Text(LOCTEXT("ChartTitle", "Damage the player takes in the whole fight, by enemy level"))
			]
			+ SVerticalBox::Slot().FillHeight(1.f).Padding(4.f)
			[
				SAssignNew(Chart, SBalanceCurveChart)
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
			SNew(SBox).WidthOverride(80.f)[SNew(STextBlock).Text(Name)]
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
			SNew(STextBlock).Font(Font).Text(FText::Format(LOCTEXT("SetupRow", "{0}: {1}"), Setup.Name, Setup.GetSummary()))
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
	// The curve goes through every enemy level itself.
	Details->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([](const FPropertyAndParent& Property)
	{
		return Property.Property.GetFName() != GET_MEMBER_NAME_CHECKED(UBalancePreset, EnemyLevel);
	}));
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
	Chart->SetSetups(MoveTemp(Setups));
}

namespace BalanceLabTabPrivate
{
	const FName TabName = TEXT("BalanceLab");

	TSharedRef<SDockTab> Spawn(const FSpawnTabArgs& Args)
	{
		return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SBalanceLabWindow)];
	}

	void AddToMenu()
	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
		FToolMenuSection& Section = Menu->FindOrAddSection("TypicalShooter", LOCTEXT("MenuSection", "Typical Shooter"));
		Section.AddMenuEntry(TabName, LOCTEXT("MenuEntry", "Balance Lab"), LOCTEXT("MenuEntryTip", "How far a setup gets in a fight, and what it depends on"),
			FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&BalanceLabTab::Open)));
	}

	FAutoConsoleCommand OpenCommand(TEXT("TypicalShooter.BalanceLab"), TEXT("Opens the balance lab"), FConsoleCommandDelegate::CreateStatic(&BalanceLabTab::Open));
}

void BalanceLabTab::Register()
{
	using namespace BalanceLabTabPrivate;
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabName, FOnSpawnTab::CreateStatic(&Spawn))
		.SetDisplayName(LOCTEXT("TabTitle", "Balance Lab"))
		.SetMenuType(ETabSpawnerMenuType::Hidden); // opened from the Tools menu entry
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&AddToMenu));
}

void BalanceLabTab::Unregister()
{
	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BalanceLabTabPrivate::TabName);
	}
}

void BalanceLabTab::Open()
{
	if (!FGlobalTabmanager::Get()->HasTabSpawner(BalanceLabTabPrivate::TabName))
	{
		Register(); // compiled into a running editor
	}
	FGlobalTabmanager::Get()->TryInvokeTab(BalanceLabTabPrivate::TabName);
}

#undef LOCTEXT_NAMESPACE
