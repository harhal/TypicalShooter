#include "BalanceLab/SBalanceSetupPanel.h"

#include "AssetRegistry/AssetData.h"
#include "AssetToolsModule.h"
#include "BalanceLab/BalanceLabModel.h"
#include "IAssetTools.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyEditorModule.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

void SBalanceSetupPanel::Construct(const FArguments& InArgs, FBalanceLabModel& InModel)
{
	Model = &InModel;
	Setup = MakeDetails(Model->GetPreset(), [this] { Model->ResetRandomSetups(); Model->Recalculate(); });
	Randomizer = MakeDetails(Model->GetRandomizer(), [this] { Model->ResetRandomSetups(); });
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
		[
			MakePresetRow()
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(8.f, 4.f)
		[
			MakeRandomRow()
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()[Setup.ToSharedRef()]
			+ SScrollBox::Slot()[Randomizer.ToSharedRef()]
		]
	];
}

TSharedRef<SWidget> SBalanceSetupPanel::MakePresetRow()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("Preset", "Preset"))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(SObjectPropertyEntryBox)
			.AllowedClass(UBalancePreset::StaticClass())
			.DisplayThumbnail(false)
			.ObjectPath_Lambda([this] { return PresetPath; })
			.OnObjectChanged(this, &SBalanceSetupPanel::LoadPreset)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(4.f, 0.f, 0.f, 0.f)
		[
			SNew(SButton)
			.Text(LOCTEXT("SavePreset", "Save as..."))
			.ToolTipText(LOCTEXT("SavePresetTip", "The setup and the fight as a new preset asset. The loaded asset is never changed from here."))
			.OnClicked_Lambda([this] { SavePreset(); return FReply::Handled(); })
		];
}

TSharedRef<SWidget> SBalanceSetupPanel::MakeRandomRow()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.Text(LOCTEXT("Roll", "Roll setup"))
			.ToolTipText(LOCTEXT("RollTip", "Replaces the items by the starting ones plus random loot of the Loot Level, laid out for damage"))
			.OnClicked_Lambda([this]
			{
				Model->RollSetup();
				Setup->ForceRefresh();
				return FReply::Handled();
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f)
		[
			SNew(SCheckBox)
			.ToolTipText(LOCTEXT("SpreadTip", "Where random setups end up: 1 of 10 is below, half, 1 of 10 is above"))
			.IsChecked_Lambda([this] { return Model->IsSpreadShown() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](const ECheckBoxState State) { Model->SetShowSpread(State == ECheckBoxState::Checked); })
			[
				SNew(STextBlock).Text(LOCTEXT("Spread", "Spread of random setups"))
			]
		];
}

TSharedRef<IDetailsView> SBalanceSetupPanel::MakeDetails(UObject& Object, TFunction<void()> OnChanged) const
{
	FDetailsViewArgs Args;
	Args.bAllowSearch = false;
	Args.bShowScrollBar = false;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	const TSharedRef<IDetailsView> Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	Details->SetObject(&Object);
	Details->OnFinishedChangingProperties().AddSPLambda(this, [OnChanged = MoveTemp(OnChanged)](const FPropertyChangedEvent&) { OnChanged(); });
	return Details;
}

void SBalanceSetupPanel::LoadPreset(const FAssetData& Asset)
{
	if (const UBalancePreset* Preset = Cast<UBalancePreset>(Asset.GetAsset()))
	{
		PresetPath = Asset.GetObjectPathString();
		Model->LoadPreset(*Preset);
		Setup->SetObject(&Model->GetPreset());
	}
}

void SBalanceSetupPanel::SavePreset()
{
	IAssetTools& Tools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	// Docs/ContentLayout.md
	const FString Folder = TEXT("/Game/Balance/Presets/Common/Common/Common");
	if (const UObject* Saved = Tools.DuplicateAssetWithDialog(TEXT("DA_Preset_New"), Folder, &Model->GetPreset()))
	{
		PresetPath = Saved->GetPathName();
	}
}

#undef LOCTEXT_NAMESPACE
