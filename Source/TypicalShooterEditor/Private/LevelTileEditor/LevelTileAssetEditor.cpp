#include "LevelTileEditor/LevelTileAssetEditor.h"

#include "Editor.h"
#include "EditorLook/EditorLook.h"
#include "Engine/Blueprint.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Tiles/LevelCellsTile.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "LevelTileEditor/LevelTilePrefabs.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "Widgets/Docking/SDockTab.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace LevelTileAssetEditorPrivate
{
	FText GetRoomKindName(const ELevelRoomKind Kind)
	{
		return StaticEnum<ELevelRoomKind>()->GetDisplayNameTextByValue(static_cast<int64>(Kind));
	}
}

ULevelTile* FLevelTileAssetEditor::GetTile() const
{
	return Cast<ULevelTile>(GetAsset());
}

ULevelCellsTile* FLevelTileAssetEditor::GetCellsTile() const
{
	return Cast<ULevelCellsTile>(GetAsset());
}

TSharedRef<FTabManager::FLayout> FLevelTileAssetEditor::MakeLayout() const
{
	if (!GetCellsTile())
	{
		return FLevelTileEditorToolkit::MakeLayout();
	}
	// Viewport | cells over details over issues.
	const FLevelTileEditorWindow& Look = GetLook();
	return FTabManager::NewLayout(Look.Layout)
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(MakeStack(ELevelTileEditorTab::Viewport, Look.ViewportShare)->SetHideTabWell(true))
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(1.f - Look.ViewportShare)
				->Split(MakeStack(ELevelTileEditorTab::Cells, Look.OwnTabShare))
				->Split(MakeStack(ELevelTileEditorTab::Details, 1.f - Look.OwnTabShare - Look.IssuesShare))
				->Split(MakeStack(ELevelTileEditorTab::Issues, Look.IssuesShare))));
}

void FLevelTileAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FLevelTileEditorToolkit::RegisterTabSpawners(InTabManager);
	if (ULevelCellsTile* Tile = GetCellsTile())
	{
		CellsPanel = SNew(SLevelCoreCellsPanel).Core(Tile);
		RegisterTab(*InTabManager, ELevelTileEditorTab::Cells, CellsPanel.ToSharedRef());
	}
}

void FLevelTileAssetEditor::SetContext(ELevelRoomKind InRoomKind, int32 InLayers)
{
	RoomKind = InRoomKind;
	Layers = FMath::Clamp(InLayers, 1, ULevelTileEditorSettings::Get().MaxLayers);
	Refresh();
}

void FLevelTileAssetEditor::SetCoreRotation(const int32 Steps)
{
	CoreRotation = HexFaces::Wrap(Steps);
	Refresh();
}

void FLevelTileAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowTile(GetTile(), nullptr, RoomKind, Layers, CoreRotation);
}

void FLevelTileAssetEditor::ExtendToolbar(FToolBarBuilder& Builder)
{
	using namespace LevelTileAssetEditorPrivate;
	Builder.BeginSection(GetToolkitFName());
	Builder.AddComboButton(FUIAction(), FOnGetContent::CreateSP(this, &FLevelTileAssetEditor::MakeRoomKindMenu),
		TAttribute<FText>::CreateLambda([this] { return FText::Format(LevelTileEditorText::Get(ELevelTileEditorText::RoomKindLabel), GetRoomKindName(RoomKind)); }),
		LevelTileEditorText::Get(ELevelTileEditorText::RoomKindTip),
		FSlateIcon(), false);
	Builder.AddWidget(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::None))
		[
			SNew(STextBlock).Text(LevelTileEditorText::Get(ELevelTileEditorText::LayersLabel))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).MinDesiredWidth(ULevelTileEditorSettings::Get().NumberWidth)
			[
				SNew(SSpinBox<int32>)
				.MinValue(1).MaxValue(ULevelTileEditorSettings::Get().MaxLayers)
				.Value_Lambda([this] { return Layers; })
				.OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type) { SetContext(RoomKind, Value); })
				.ToolTipText(LevelTileEditorText::Get(ELevelTileEditorText::LayersTip))
			]
		]);
	if (GetCellsTile())
	{
		Builder.AddWidget(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::None, EEditorSpace::Small, EEditorSpace::None))
			[
				SNew(STextBlock).Text(LevelTileEditorText::Get(ELevelTileEditorText::RotationLabel))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).MinDesiredWidth(ULevelTileEditorSettings::Get().NumberWidth)
				[
					SNew(SSpinBox<int32>)
					.MinValue(0).MaxValue(HexFaces::Num - 1)
					.Value_Lambda([this] { return CoreRotation; })
					.OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type) { SetCoreRotation(Value); })
					.ToolTipText(LevelTileEditorText::Get(ELevelTileEditorText::RotationTip))
				]
			]);
	}
	Builder.AddToolBarButton(
		FUIAction(FExecuteAction::CreateSP(this, &FLevelTileAssetEditor::CreatePrefab), FCanExecuteAction::CreateSP(this, &FLevelTileAssetEditor::CanCreatePrefab)),
		NAME_None, LevelTileEditorText::Get(ELevelTileEditorText::CreatePrefab),
		LevelTileEditorText::Get(ELevelTileEditorText::CreatePrefabTip),
		EditorLook::GetIcon(EEditorIcon::Add));
	Builder.EndSection();
}

TSharedRef<SWidget> FLevelTileAssetEditor::MakeRoomKindMenu()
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
			FUIAction(FExecuteAction::CreateLambda([this, Kind] { SetContext(Kind, Layers); }),
				FCanExecuteAction(), FIsActionChecked::CreateLambda([this, Kind] { return RoomKind == Kind; })),
			NAME_None, EUserInterfaceActionType::RadioButton);
	}
	return Menu.MakeWidget();
}

void FLevelTileAssetEditor::CreatePrefab()
{
	ULevelTile* Tile = GetTile();
	if (UBlueprint* Created = Tile ? LevelTilePrefabs::CreatePrefab(*Tile, LevelTilePrefabs::GetTemplateSet()) : nullptr)
	{
		GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Created);
	}
}

bool FLevelTileAssetEditor::CanCreatePrefab() const
{
	const ULevelTile* Tile = GetTile();
	return Tile && LevelTilePrefabs::GetParentClass(*Tile, LevelTilePrefabs::GetTemplateSet()) != nullptr;
}
