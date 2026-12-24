#include "SLevelTileBlueprintIssues.h"

#include "EditorLook/EditorLook.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelTileEditor/LevelTileBlueprintPreview.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "SLevelTileIssueList.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SLevelTileBlueprintIssues::Construct(const FArguments& InArgs, const TSharedRef<FLevelTileBlueprintPreview>& InPreview)
{
	Preview = InPreview;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Small))
		[
			MakeView()
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SAssignNew(List, SLevelTileIssueList)
		]
	];
	InPreview->OnRefreshed().AddSP(this, &SLevelTileBlueprintIssues::ShowIssues);
	ShowIssues();
}

TSharedRef<SWidget> SLevelTileBlueprintIssues::MakeView()
{
	using ESlot = ELevelTileEditorText;
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SComboButton)
			.OnGetMenuContent(this, &SLevelTileBlueprintIssues::MakeRoomKindMenu)
			.ToolTipText(LevelTileEditorText::Get(ESlot::RoomKindTip))
			.ButtonContent()
			[
				SNew(STextBlock).Text_Lambda([this]
				{
					return FText::Format(LevelTileEditorText::Get(ESlot::RoomKindLabel), StaticEnum<ELevelRoomKind>()->GetDisplayNameTextByValue(static_cast<int64>(GetView().RoomKind)));
				})
			]
		];
	Row->AddSlot().AutoWidth()[MakeNumber(LevelTileEditorText::Get(ESlot::LayersLabel), LevelTileEditorText::Get(ESlot::LayersTip),
		1, ULevelTileEditorSettings::Get().MaxLayers, &FLevelTilePreviewView::Layers)];
	const TSharedPtr<FLevelTileBlueprintPreview> Shown = Preview.Pin();
	if (Shown && Cast<ALevelCellsTileActor>(Shown->GetTile()))
	{
		Row->AddSlot().AutoWidth()[MakeNumber(LevelTileEditorText::Get(ESlot::RotationLabel), LevelTileEditorText::Get(ESlot::RotationTip),
			0, HexFaces::Num - 1, &FLevelTilePreviewView::CoreRotation)];
	}
	return Row;
}

TSharedRef<SWidget> SLevelTileBlueprintIssues::MakeNumber(const FText& Label, const FText& Tip, const int32 Min, const int32 Max, int32 FLevelTilePreviewView::* Value)
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::None, EEditorSpace::Small, EEditorSpace::None))
		[
			SNew(STextBlock).Text(Label)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).MinDesiredWidth(ULevelTileEditorSettings::Get().NumberWidth)
			[
				SNew(SSpinBox<int32>)
				.MinValue(Min).MaxValue(Max)
				.Value_Lambda([this, Value] { return GetView().*Value; })
				.OnValueCommitted_Lambda([this, Value](const int32 New, ETextCommit::Type)
				{
					if (const TSharedPtr<FLevelTileBlueprintPreview> Shown = Preview.Pin())
					{
						FLevelTilePreviewView View = Shown->GetView();
						View.*Value = New;
						Shown->SetView(View);
					}
				})
				.ToolTipText(Tip)
			]
		];
}

TSharedRef<SWidget> SLevelTileBlueprintIssues::MakeRoomKindMenu()
{
	FMenuBuilder Menu(true, nullptr);
	const UEnum* Enum = StaticEnum<ELevelRoomKind>();
	for (int32 Index = 0; Index < Enum->NumEnums() - 1; ++Index)
	{
		if (Enum->HasMetaData(TEXT("Hidden"), Index))
		{
			continue;
		}
		const ELevelRoomKind Kind = static_cast<ELevelRoomKind>(Enum->GetValueByIndex(Index));
		Menu.AddMenuEntry(Enum->GetDisplayNameTextByIndex(Index), FText(), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSP(this, &SLevelTileBlueprintIssues::SetRoomKind, Kind),
				FCanExecuteAction(), FIsActionChecked::CreateLambda([this, Kind] { return GetView().RoomKind == Kind; })),
			NAME_None, EUserInterfaceActionType::RadioButton);
	}
	return Menu.MakeWidget();
}

void SLevelTileBlueprintIssues::SetRoomKind(const ELevelRoomKind Kind)
{
	if (const TSharedPtr<FLevelTileBlueprintPreview> Shown = Preview.Pin())
	{
		FLevelTilePreviewView View = Shown->GetView();
		View.RoomKind = Kind;
		Shown->SetView(View);
	}
}

FLevelTilePreviewView SLevelTileBlueprintIssues::GetView() const
{
	const TSharedPtr<FLevelTileBlueprintPreview> Shown = Preview.Pin();
	return Shown ? Shown->GetView() : FLevelTilePreviewView();
}

void SLevelTileBlueprintIssues::ShowIssues()
{
	if (const TSharedPtr<FLevelTileBlueprintPreview> Shown = Preview.Pin())
	{
		List->SetIssues(Shown->GetIssues());
	}
}
