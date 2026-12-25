// FLevelPieceSpawner: the look of spawned pieces — the role's material (a style override, else the theme's master
// material), the theme's colours into dynamic instances (Run R15, LevelTiles R4, BiomeSettings R4).

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "Components/MeshComponent.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/LevelThemeSettings.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace LevelPieceSpawnerTheme
{
	/** The actor's meshes a theme may restyle: those of the tile's themed part but the ones keeping their own materials. */
	TInlineComponentArray<UMeshComponent*> GetThemedMeshes(AActor& Actor)
	{
		TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
		const ALevelTileActor* Tile = Cast<ALevelTileActor>(&Actor);
		const USceneComponent* Part = Tile ? Tile->GetThemedPart() : nullptr;
		Meshes.RemoveAll([Part](const UMeshComponent* Mesh)
		{
			return Mesh->ComponentHasTag(ULevelThemeSettings::Get().KeepMaterialTag) || (Part && !Mesh->IsAttachedTo(Part));
		});
		return Meshes;
	}
}

FLevelThemeColors FLevelPieceSpawner::GetColors(const ULevelTheme* Theme)
{
	return Theme ? Theme->Colors : FLevelThemeColors();
}

void FLevelPieceSpawner::ApplyLook(AActor& Actor, const ELevelTileRole Role, const ULevelTheme* Theme, const ULevelRoomStyle* Style)
{
	if (UMaterialInterface* Material = LevelRoomStyles::GetMaterial(Theme, Style, Role).LoadSynchronous())
	{
		TInlineComponentArray<UMeshComponent*> Meshes = LevelPieceSpawnerTheme::GetThemedMeshes(Actor);
		for (UMeshComponent* Mesh : Meshes)
		{
			for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
			{
				Mesh->SetMaterial(Slot, Material);
			}
		}
	}
	ApplyColors(Actor, GetColors(Theme));
}

void FLevelPieceSpawner::ApplyColors(AActor& Actor, const FLevelThemeColors& Colors)
{
	if (!Colors.HasColors())
	{
		return;
	}
	TInlineComponentArray<UMeshComponent*> Meshes = LevelPieceSpawnerTheme::GetThemedMeshes(Actor);
	for (UMeshComponent* Mesh : Meshes)
	{
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			if (UMaterialInstanceDynamic* Instance = Mesh->CreateAndSetMaterialInstanceDynamic(Slot))
			{
				Colors.ApplyTo(*Instance);
			}
		}
	}
}
