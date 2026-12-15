#include "LevelTileEditor/LevelTileSetAssetEditor.h"

#include "Editor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "SLevelTileSetList.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

const FName FLevelTileSetAssetEditor::ToolkitName(TEXT("LevelTileSetAssetEditor"));
const FName FLevelTileSetAssetEditor::TilesTabId(TEXT("LevelTileEditor_Tiles"));

ULevelTileSet* FLevelTileSetAssetEditor::GetSet() const
{
	return Cast<ULevelTileSet>(GetAsset());
}

TArray<const ULevelTile*> FLevelTileSetAssetEditor::GetListedTiles() const
{
	TArray<const ULevelTile*> Tiles;
	if (const ULevelTileSet* Set = GetSet())
	{
		if (!Set->Roles.IsEmpty())
		{
			for (const FLevelTileSetRole& Role : Set->Roles)
			{
				for (const FLevelTileSetEntry& Entry : Role.Entries)
				{
					if (Entry.Tile)
					{
						Tiles.Add(Entry.Tile);
					}
				}
			}
		}
	}
	Tiles.StableSort([](const ULevelTile& A, const ULevelTile& B) { return A.Role < B.Role; });
	return Tiles;
}

FText FLevelTileSetAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("SetEditor", "Level Tile Set Editor");
}

void FLevelTileSetAssetEditor::SelectTile(const ULevelTile* Tile)
{
	Selected = Tile;
	Refresh();
}

void FLevelTileSetAssetEditor::NextVariant()
{
	ALevelTilePreview* Preview = GetScene().GetTilePreview();
	if (Preview)
	{
		Preview->NextVariant();
		SelectTile(Preview->Tile);
	}
}

void FLevelTileSetAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	const TArray<const ULevelTile*> Tiles = GetListedTiles();
	if (!Tiles.Contains(Selected.Get()))
	{
		Selected = Tiles.IsEmpty() ? nullptr : Tiles[0];
	}
	InScene.ShowTile(Selected.Get(), GetSet(), ELevelRoomKind::Corridor, 1);
	if (List)
	{
		if (const ULevelTileSet* Set = GetSet())
		{
			List->SetRoles(Set->Roles, Selected.Get());
		}
		else
		{
			List->SetTiles(Tiles, Selected.Get());
		}
	}
}

bool FLevelTileSetAssetEditor::IsShownObject(const UObject* Object) const
{
	const ULevelTileSet* Set = GetSet();
	return Object && (Object == Set || (Set && Set->Roles.ContainsByPredicate([Object](const FLevelTileSetRole& Role)
		{
			return Role.Entries.ContainsByPredicate([Object](const FLevelTileSetEntry& Entry) { return Entry.Tile == Object; });
		})));
}

void FLevelTileSetAssetEditor::GatherIssues(const FLevelTileEditorScene& InScene, TArray<FLevelTileIssue>& Out) const
{
	if (const ULevelTileSet* Set = GetSet())
	{
		Out.Append(LevelTileValidation::CheckSet(*Set));
	}
	for (FLevelTileIssue Issue : InScene.GetIssues())
	{
		Issue.Message = FString::Printf(TEXT("%s: %s"), Selected.IsValid() ? *Selected->GetName() : TEXT("Tile"), *Issue.Message);
		Out.Add(Issue);
	}
}

TSharedRef<FTabManager::FLayout> FLevelTileSetAssetEditor::MakeLayout() const
{
	return FTabManager::NewLayout(GetLayoutName())
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(FTabManager::NewStack()->SetSizeCoefficient(0.28f)->AddTab(TilesTabId, ETabState::OpenedTab))
			->Split(FTabManager::NewStack()->SetSizeCoefficient(0.44f)->AddTab(ViewportTabId, ETabState::OpenedTab)->SetHideTabWell(true))
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(0.28f)
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.6f)->AddTab(DetailsTabId, ETabState::OpenedTab))
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.4f)->AddTab(IssuesTabId, ETabState::OpenedTab))));
}

void FLevelTileSetAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FLevelTileEditorToolkit::RegisterTabSpawners(InTabManager);
	List = SNew(SLevelTileSetList)
		.OnSelected_Lambda([this](const ULevelTile* Tile) { SelectTile(Tile); })
		.OnOpened_Lambda([](const ULevelTile* Tile)
		{
			GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(const_cast<ULevelTile*>(Tile));
		});
	const TSharedPtr<SLevelTileSetList> Content = List;
	InTabManager->RegisterTabSpawner(TilesTabId, FOnSpawnTab::CreateLambda([Content](const FSpawnTabArgs&) { return SNew(SDockTab)[Content.ToSharedRef()]; }))
		.SetDisplayName(LOCTEXT("Tiles", "Tiles")).SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FLevelTileSetAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FLevelTileEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(TilesTabId);
}

void FLevelTileSetAssetEditor::ExtendToolbar(FToolBarBuilder& Builder)
{
	Builder.BeginSection("LevelTileSet");
	Builder.AddToolBarButton(FUIAction(FExecuteAction::CreateSP(this, &FLevelTileSetAssetEditor::NextVariant)),
		NAME_None, LOCTEXT("NextVariant", "Next Variant"), LOCTEXT("NextVariantTip", "Show the next tile of the chosen one's role"),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.ArrowRight"));
	Builder.EndSection();
}

#undef LOCTEXT_NAMESPACE
