// FLevelPieceSpawner: a theme on spawned pieces — materials by tile role, colours into dynamic instances (Run R15,
// LevelTiles R4).

#include "LevelGen/Rooms/LevelPieceSpawner.h"

#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace LevelPieceSpawnerTheme
{
	void SetColors(UMaterialInstanceDynamic& Instance, const FLevelVisualTheme& Theme)
	{
		if (Theme.bBaseColor)
		{
			Instance.SetVectorParameterValue(FLevelVisualTheme::BaseParameter, Theme.BaseColor);
		}
		if (Theme.bAccentColor)
		{
			Instance.SetVectorParameterValue(FLevelVisualTheme::AccentParameter, Theme.AccentColor);
		}
		if (Theme.bEmissiveColor)
		{
			Instance.SetVectorParameterValue(FLevelVisualTheme::EmissiveParameter, Theme.EmissiveColor);
		}
	}
}

void FLevelPieceSpawner::ApplyTheme(AActor& Actor, const ELevelTileRole Role, const FLevelVisualTheme& Theme)
{
	if (UMaterialInterface* Material = Theme.GetMaterial(Role).LoadSynchronous())
	{
		TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
		for (UMeshComponent* Mesh : Meshes)
		{
			for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
			{
				Mesh->SetMaterial(Slot, Material);
			}
		}
	}
	ApplyColors(Actor, Theme);
}

void FLevelPieceSpawner::ApplyColors(AActor& Actor, const FLevelVisualTheme& Theme)
{
	if (!Theme.HasColors())
	{
		return;
	}
	TInlineComponentArray<UMeshComponent*> Meshes(&Actor);
	for (UMeshComponent* Mesh : Meshes)
	{
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			if (UMaterialInstanceDynamic* Instance = Mesh->CreateAndSetMaterialInstanceDynamic(Slot))
			{
				LevelPieceSpawnerTheme::SetColors(*Instance, Theme);
			}
		}
	}
}
