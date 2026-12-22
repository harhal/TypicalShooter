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
			+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 2.f, 8.f, 8.f)
			[
				MakeSlider(LOCTEXT("Headshots", "Headshots"), LOCTEXT("HeadshotsTip", "Share of those hits that land in the head"),
					&FBalanceLabModel::GetHeadShare, &FBalanceLabModel::SetHeadShare)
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
				SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 16)).Text_Lambda([this] { return Model.GetSummary(); })
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(12.f, 0.f, 12.f, 4.f)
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
	Model.GetChangedDelegate().AddSP(this, &SBalanceLabWindow::ShowCurve);
	ShowCurve();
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

void SBalanceLabWindow::ShowCurve()
{
	Chart->SetCurve(Model.GetCurve(), Model.GetLimit(), Model.GetPlayerHealth());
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
