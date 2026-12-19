#include "LevelTileEditor/LevelTileAssetEditor.h"

#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LevelGen/Tiles/LevelCellsTile.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTilePrefabs.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "Widgets/Docking/SDockTab.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

const FName FLevelTileAssetEditor::ToolkitName(TEXT("LevelTileAssetEditor"));
const FName FLevelTileAssetEditor::CellsTabId(TEXT("LevelTileEditor_CoreCells"));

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

FName FLevelTileAssetEditor::GetLayoutName() const
{
	return GetCellsTile() ? TEXT("LevelCoreAssetEditor_Layout_v1") : TEXT("LevelTileAssetEditor_Layout_v1");
}

TSharedRef<FTabManager::FLayout> FLevelTileAssetEditor::MakeLayout() const
{
	if (!GetCellsTile())
	{
		return FLevelTileEditorToolkit::MakeLayout();
	}
	// Viewport | cells over details over issues.
	return FTabManager::NewLayout(GetLayoutName())
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(FTabManager::NewStack()->SetSizeCoefficient(0.6f)->AddTab(ViewportTabId, ETabState::OpenedTab)->SetHideTabWell(true))
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(0.4f)
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.5f)->AddTab(CellsTabId, ETabState::OpenedTab))
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.3f)->AddTab(DetailsTabId, ETabState::OpenedTab))
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.2f)->AddTab(IssuesTabId, ETabState::OpenedTab))));
}

void FLevelTileAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FLevelTileEditorToolkit::RegisterTabSpawners(InTabManager);
	if (ULevelCellsTile* Tile = GetCellsTile())
	{
		CellsPanel = SNew(SLevelCoreCellsPanel).Core(Tile);
		const TSharedRef<SLevelCoreCellsPanel> Panel = CellsPanel.ToSharedRef();
		InTabManager->RegisterTabSpawner(CellsTabId, FOnSpawnTab::CreateLambda([Panel](const FSpawnTabArgs&) { return SNew(SDockTab)[Panel]; }))
			.SetDisplayName(LOCTEXT("Cells", "Cells")).SetGroup(WorkspaceMenuCategory.ToSharedRef());
	}
}

void FLevelTileAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FLevelTileEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(CellsTabId);
}

FText FLevelTileAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("TileEditor", "Level Tile Editor");
}

void FLevelTileAssetEditor::SetContext(ELevelRoomKind InRoomKind, int32 InLayers)
{
	RoomKind = InRoomKind;
	Layers = FMath::Clamp(InLayers, 1, 2);
	Refresh();
}

void FLevelTileAssetEditor::SetCoreRotation(const int32 Steps)
{
	CoreRotation = ((Steps % 6) + 6) % 6;
	Refresh();
}

void FLevelTileAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	InScene.ShowTile(GetTile(), nullptr, RoomKind, Layers, CoreRotation);
}

void FLevelTileAssetEditor::ExtendToolbar(FToolBarBuilder& Builder)
{
	using namespace LevelTileAssetEditorPrivate;
	Builder.BeginSection("LevelTile");
	Builder.AddComboButton(FUIAction(), FOnGetContent::CreateSP(this, &FLevelTileAssetEditor::MakeRoomKindMenu),
		TAttribute<FText>::CreateLambda([this] { return FText::Format(LOCTEXT("RoomKindLabel", "Room: {0}"), GetRoomKindName(RoomKind)); }),
		LOCTEXT("RoomKindTip", "Kind of the room the piece stands in (the tile's Room Kinds filter)"),
		FSlateIcon(), false);
	Builder.AddWidget(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f)
		[
			SNew(STextBlock).Text(LOCTEXT("LayersLabel", "Layers"))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).MinDesiredWidth(50.f)
			[
				SNew(SSpinBox<int32>)
				.MinValue(1).MaxValue(2)
				.Value_Lambda([this] { return Layers; })
				.OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type) { SetContext(RoomKind, Value); })
				.ToolTipText(LOCTEXT("LayersTip", "Height of a chamfer in layers"))
			]
		]);
	if (GetCellsTile())
	{
		Builder.AddWidget(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8.f, 0.f, 4.f, 0.f)
			[
				SNew(STextBlock).Text(LOCTEXT("RotationLabel", "Rotation"))
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBox).MinDesiredWidth(50.f)
				[
					SNew(SSpinBox<int32>)
					.MinValue(0).MaxValue(5)
					.Value_Lambda([this] { return CoreRotation; })
					.OnValueCommitted_Lambda([this](int32 Value, ETextCommit::Type) { SetCoreRotation(Value); })
					.ToolTipText(LOCTEXT("RotationTip", "The core's turn in 60 degree steps, as the builder may place it; its cells turn along"))
				]
			]);
	}
	Builder.AddToolBarButton(
		FUIAction(FExecuteAction::CreateSP(this, &FLevelTileAssetEditor::CreatePrefab), FCanExecuteAction::CreateSP(this, &FLevelTileAssetEditor::CanCreatePrefab)),
		NAME_None, LOCTEXT("CreatePrefab", "Create Prefab"),
		LOCTEXT("CreatePrefabTip", "New Blueprint next to the tile, a child of its prefab (or of the template set's tile of its role); becomes the tile's prefab"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Plus"));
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

#undef LOCTEXT_NAMESPACE
