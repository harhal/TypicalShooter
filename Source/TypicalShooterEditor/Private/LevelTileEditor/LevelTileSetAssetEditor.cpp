#include "LevelTileEditor/LevelTileSetAssetEditor.h"

#include "Content/ProblemText.h"
#include "Editor.h"
#include "EditorLook/EditorLook.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "SLevelTileSetList.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Docking/SDockTab.h"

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
		Issue.Message = PROBLEM_TEXT(TEXT("%s: %s"), *GetNameSafe(Selected.Get()), *Issue.Message);
		Out.Add(Issue);
	}
}

TSharedRef<FTabManager::FLayout> FLevelTileSetAssetEditor::MakeLayout() const
{
	const FLevelTileEditorWindow& Look = GetLook();
	return FTabManager::NewLayout(Look.Layout)
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(MakeStack(ELevelTileEditorTab::Tiles, Look.OwnTabShare))
			->Split(MakeStack(ELevelTileEditorTab::Viewport, Look.ViewportShare)->SetHideTabWell(true))
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(1.f - Look.OwnTabShare - Look.ViewportShare)
				->Split(MakeStack(ELevelTileEditorTab::Details, 1.f - Look.IssuesShare))
				->Split(MakeStack(ELevelTileEditorTab::Issues, Look.IssuesShare))));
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
	RegisterTab(*InTabManager, ELevelTileEditorTab::Tiles, List.ToSharedRef());
}

void FLevelTileSetAssetEditor::ExtendToolbar(FToolBarBuilder& Builder)
{
	Builder.BeginSection(GetToolkitFName());
	Builder.AddToolBarButton(FUIAction(FExecuteAction::CreateSP(this, &FLevelTileSetAssetEditor::NextVariant)),
		NAME_None, LevelTileEditorText::Get(ELevelTileEditorText::NextVariant), LevelTileEditorText::Get(ELevelTileEditorText::NextVariantTip),
		EditorLook::GetIcon(EEditorIcon::Next));
	Builder.EndSection();
}
