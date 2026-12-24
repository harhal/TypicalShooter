#include "LevelTileEditor/LevelTileSetAssetEditor.h"

#include "Content/ProblemText.h"
#include "Editor.h"
#include "EditorLook/EditorLook.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LevelGen/Tiles/LevelTileActor.h"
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

TArray<TSubclassOf<ALevelTileActor>> FLevelTileSetAssetEditor::GetListedTiles() const
{
	const ULevelTileSet* Set = GetSet();
	TArray<FLevelTileSetRole> Roles = Set ? Set->Roles : TArray<FLevelTileSetRole>();
	Roles.StableSort([](const FLevelTileSetRole& A, const FLevelTileSetRole& B) { return A.Role < B.Role; });
	TArray<TSubclassOf<ALevelTileActor>> Tiles;
	for (const FLevelTileSetRole& Role : Roles)
	{
		for (const FLevelTileSetEntry& Entry : Role.Entries)
		{
			if (UClass* Class = Entry.TileClass.LoadSynchronous())
			{
				Tiles.Add(Class);
			}
		}
	}
	return Tiles;
}

TSubclassOf<ALevelTileActor> FLevelTileSetAssetEditor::GetSelectedTile() const
{
	return Selected.Get();
}

void FLevelTileSetAssetEditor::SelectTile(const TSubclassOf<ALevelTileActor>& TileClass)
{
	Selected = TileClass.Get();
	Refresh();
}

void FLevelTileSetAssetEditor::NextVariant()
{
	ALevelTilePreview* Preview = GetScene().GetTilePreview();
	if (Preview)
	{
		Preview->NextVariant();
		SelectTile(Preview->TileClass);
	}
}

void FLevelTileSetAssetEditor::ShowAsset(FLevelTileEditorScene& InScene)
{
	const TArray<TSubclassOf<ALevelTileActor>> Tiles = GetListedTiles();
	if (!Tiles.Contains(GetSelectedTile()))
	{
		Selected = Tiles.IsEmpty() ? nullptr : Tiles[0].Get();
	}
	InScene.ShowTile(GetSelectedTile(), GetSet(), ELevelRoomKind::Corridor, 1);
	if (const ULevelTileSet* Set = GetSet(); Set && List)
	{
		List->SetRoles(Set->Roles, GetSelectedTile());
	}
}

bool FLevelTileSetAssetEditor::IsShownObject(const UObject* Object) const
{
	const ULevelTileSet* Set = GetSet();
	// A tile's data are its class's defaults.
	const UClass* Class = Object && Object->IsTemplate() ? Object->GetClass() : Cast<UClass>(Object);
	return Object && (Object == Set || (Class && GetListedTiles().Contains(Class)));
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
		.OnSelected_Lambda([this](const TSubclassOf<ALevelTileActor>& Tile) { SelectTile(Tile); })
		.OnOpened_Lambda([](const TSubclassOf<ALevelTileActor>& Tile)
		{
			if (UObject* Blueprint = Tile ? Tile->ClassGeneratedBy.Get() : nullptr)
			{
				GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Blueprint);
			}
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
