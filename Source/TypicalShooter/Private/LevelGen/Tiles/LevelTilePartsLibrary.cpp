#include "LevelGen/Tiles/LevelTilePartsLibrary.h"

#include "Components/MeshComponent.h"
#include "LevelGen/Tiles/LevelTileParts.h"
#include "Materials/MaterialInstanceDynamic.h"

void ULevelTilePartsLibrary::ShowParts(const USceneComponent* Group, const bool bShown)
{
	if (Group)
	{
		LevelTileParts::SetShown(*Group, bShown);
	}
}

void ULevelTilePartsLibrary::ShowMaterial(UMeshComponent* Mesh, UMaterialInterface* Material, const FLevelThemeColors& Colors)
{
	if (!Mesh || !Material)
	{
		return;
	}
	if (Colors.HasColors())
	{
		UMaterialInstanceDynamic* Themed = UMaterialInstanceDynamic::Create(Material, Mesh);
		Colors.ApplyTo(*Themed);
		Material = Themed;
	}
	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		Mesh->SetMaterial(Slot, Material);
	}
}
