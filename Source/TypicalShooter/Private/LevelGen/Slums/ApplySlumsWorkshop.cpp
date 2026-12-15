// Slums content: the workshop map Lvl_SlumsWorkshop (SlumsBiome R4) — a style preview of the slums set and style, a tile
// preview per tile in a row in front of it (regenerated each run).

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace SlumsWorkshopImpl
{
	const FVector TileRowStart(-6000.0, -3000.0, 0.0);
	const FVector TileStep(0.0, 1600.0, 0.0);
	/** Room cores span up to three cells: a row of their own behind the tiles, wider apart. */
	const FVector CoreRowStart(-10000.0, -3000.0, 0.0);
	const FVector CoreStep(0.0, 3200.0, 0.0);

	template <typename T>
	T* Spawn(UWorld& World, const FVector& Location, const FString& Label)
	{
		T* Actor = World.SpawnActor<T>(T::StaticClass(), FTransform(Location));
		Actor->SetActorLabel(Label);
		return Actor;
	}

	/** Builds the previews again (properties were set after spawning); logs the tile previews' issues as errors. */
	void Rebuild(UWorld& World, int32& Errors)
	{
		const TArray<TObjectPtr<AActor>> Actors = World.PersistentLevel->Actors;
		for (AActor* Actor : Actors)
		{
			if (Actor && (Actor->IsA<ALevelStylePreview>() || Actor->IsA<ALevelTilePreview>()))
			{
				Actor->RerunConstructionScripts();
			}
			if (const ALevelTilePreview* Preview = Cast<ALevelTilePreview>(Actor))
			{
				for (const FString& Issue : Preview->Issues)
				{
					UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: slums workshop %s: %s"), *Preview->GetActorLabel(), *Issue);
					++Errors;
				}
			}
		}
	}
}

bool SlumsContent::MakeWorkshop(const ULevelTileSet& Set, const ULevelTheme& Theme, int32& Errors)
{
	using namespace SlumsWorkshopImpl;
	UWorld* World = LevelGenContent::CreateMap(*AssetPath(TEXT("Lvl_SlumsWorkshop")), FVector::ZeroVector);
	ALevelStylePreview* StylePreview = Spawn<ALevelStylePreview>(*World, FVector::ZeroVector, TEXT("StylePreview_Slums"));
	StylePreview->TileSet = &Set;
	StylePreview->Theme = &Theme;
	int32 Tiles = 0, Cores = 0;
	const TArray<TObjectPtr<const ULevelTile>> SetTiles = Set.GetTiles();
	for (int32 Index = 0; Index < SetTiles.Num(); ++Index)
	{
		const ULevelTile* Tile = SetTiles[Index];
		const bool bCore = Tile->Role == ELevelTileRole::Core;
		const FVector Location = bCore ? CoreRowStart + CoreStep * Cores++ : TileRowStart + TileStep * Tiles++;
		ALevelTilePreview* Preview = Spawn<ALevelTilePreview>(*World, Location, TEXT("TilePreview_") + Tile->GetName());
		Preview->Tile = Tile;
		Preview->Set = &Set;
		Preview->RoomKind = ELevelRoomKind::Corridor;
	}
	Rebuild(*World, Errors);
	const bool bSaved = LevelGenContent::SaveMap(*World);
	World->DestroyWorld(false);
	return bSaved;
}

#endif
