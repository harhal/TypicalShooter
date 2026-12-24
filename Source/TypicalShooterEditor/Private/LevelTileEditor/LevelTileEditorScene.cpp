#include "LevelTileEditor/LevelTileEditorScene.h"

#include "Engine/World.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/LevelTheme.h"

namespace LevelTileEditorScenePrivate
{
	template <typename T>
	T* Spawn(UWorld& World)
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		return World.SpawnActor<T>(T::StaticClass(), FTransform::Identity, Params);
	}
}

FLevelTileEditorScene::FLevelTileEditorScene()
	: FPreviewScene(ConstructionValues().SetEditor(true))
{
}

void FLevelTileEditorScene::ShowTile(const TSubclassOf<ALevelTileActor>& TileClass, const ULevelTileSet* Set, ELevelRoomKind RoomKind, int32 Layers, int32 CoreRotation)
{
	ClearStyle();
	if (!TilePreview)
	{
		TilePreview = LevelTileEditorScenePrivate::Spawn<ALevelTilePreview>(*GetWorld());
	}
	TilePreview->TileClass = TileClass;
	TilePreview->Set = Set;
	TilePreview->RoomKind = RoomKind;
	TilePreview->LayerCount = Layers;
	TilePreview->CoreRotation = CoreRotation;
	TilePreview->Rebuild();
	Issues = TileClass ? TilePreview->GetIssueList() : TArray<FLevelTileIssue>();
}

void FLevelTileEditorScene::ShowTheme(const ULevelTheme* Theme, const ULevelTileSet* Set, const ULevelBiome* Biome)
{
	ClearTile();
	if (!StylePreview)
	{
		StylePreview = LevelTileEditorScenePrivate::Spawn<ALevelStylePreview>(*GetWorld());
	}
	StylePreview->Theme = Theme;
	StylePreview->TileSet = Set;
	StylePreview->Biome = Biome;
	StylePreview->Rebuild();
	Issues = Theme ? LevelTileValidation::CheckTheme(*Theme) : TArray<FLevelTileIssue>();
}

FBox FLevelTileEditorScene::GetBounds() const
{
	FBox Bounds(ForceInit);
	if (TilePreview)
	{
		// The lines (cell, neighbours, envelope) hold the prefab.
		Bounds += TilePreview->GetComponentsBoundingBox(true, true);
	}
	if (StylePreview)
	{
		for (const AActor* Piece : StylePreview->GetPieces())
		{
			if (IsValid(Piece))
			{
				Bounds += Piece->GetComponentsBoundingBox(true, true);
			}
		}
	}
	return Bounds;
}

void FLevelTileEditorScene::AddReferencedObjects(FReferenceCollector& Collector)
{
	FPreviewScene::AddReferencedObjects(Collector);
	Collector.AddReferencedObject(TilePreview);
	Collector.AddReferencedObject(StylePreview);
}

void FLevelTileEditorScene::ClearTile()
{
	if (TilePreview)
	{
		TilePreview->Destroy();
		TilePreview = nullptr;
	}
}

void FLevelTileEditorScene::ClearStyle()
{
	if (StylePreview)
	{
		StylePreview->Destroy();
		StylePreview = nullptr;
	}
}
