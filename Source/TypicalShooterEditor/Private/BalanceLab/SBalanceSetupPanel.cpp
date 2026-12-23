#include "BalanceLab/SBalanceSetupPanel.h"

#include "AssetRegistry/AssetData.h"
#include "AssetToolsModule.h"
#include "BalanceLab/BalanceLabLookSettings.h"
#include "BalanceLab/BalanceLabModel.h"
#include "EditorLook/EditorLook.h"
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

void SBalanceSetupPanel::Construct(const FArguments& InArgs, FBalanceLabModel& InModel)
{
	Model = &InModel;
	Setup = MakeDetails(Model->GetPreset(), [this] { Model->ResetRandomSetups(); Model->Recalculate(); });
	Randomizer = MakeDetails(Model->GetRandomizer(), [this] { Model->ResetRandomSetups(); });
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Small))
		[
			MakePresetRow()
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Small))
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
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::None, EEditorSpace::None, EEditorSpace::Normal, EEditorSpace::None))
		[
			SNew(STextBlock).Text(BalanceText::Get(EBalanceText::Preset))
		]
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(SObjectPropertyEntryBox)
			.AllowedClass(UBalancePreset::StaticClass())
			.DisplayThumbnail(false)
			.ObjectPath_Lambda([this] { return PresetPath; })
			.OnObjectChanged(this, &SBalanceSetupPanel::LoadPreset)
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::None, EEditorSpace::None, EEditorSpace::None))
		[
			SNew(SButton)
			.Text(BalanceText::Get(EBalanceText::SavePreset))
			.ToolTipText(BalanceText::Get(EBalanceText::SavePresetTip))
			.OnClicked_Lambda([this] { SavePreset(); return FReply::Handled(); })
		];
}

TSharedRef<SWidget> SBalanceSetupPanel::MakeRandomRow()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SButton)
			.Text(BalanceText::Get(EBalanceText::Roll))
			.ToolTipText(BalanceText::Get(EBalanceText::RollTip))
			.OnClicked_Lambda([this]
			{
				Model->RollSetup();
				Setup->ForceRefresh();
				return FReply::Handled();
			})
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Wide, EEditorSpace::None))
		[
			SNew(SCheckBox)
			.ToolTipText(BalanceText::Get(EBalanceText::SpreadTip))
			.IsChecked_Lambda([this] { return Model->IsSpreadShown() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](const ECheckBoxState State) { Model->SetShowSpread(State == ECheckBoxState::Checked); })
			[
				SNew(STextBlock).Text(BalanceText::Get(EBalanceText::Spread))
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
	IAssetTools& Tools = FAssetToolsModule::GetModule().Get();
	const UBalanceLabLookSettings& Look = UBalanceLabLookSettings::Get();
	if (const UObject* Saved = Tools.DuplicateAssetWithDialog(Look.NewPresetName, Look.PresetFolder, &Model->GetPreset()))
	{
		PresetPath = Saved->GetPathName();
	}
}
