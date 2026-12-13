// Content of the slums biome (SlumsBiome), shared by its ApplyLevelGenContent steps: paths, materials, kit meshes.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "LevelGen/GreyBox/LevelKitPart.h"

class UMaterialInterface;
class ULevelTileStyle;

namespace SlumsContent
{
	/** Generated slums assets. */
	inline const TCHAR* Folder = TEXT("/Game/LevelGen/Slums");
	/** The art kit (Fab: PA_UrbanCity). */
	inline const TCHAR* KitMeshes = TEXT("/Game/PA_UrbanCity/StaticMeshes");
	inline const TCHAR* KitTextures = TEXT("/Game/PA_UrbanCity/Textures");

	/** /Game/LevelGen/Slums/<Name>. */
	FString AssetPath(const FString& Name);

	/** Kit mesh SM_<Name>. */
	TSoftObjectPtr<UStaticMesh> Mesh(const TCHAR* Name);

	/** A kit part: mesh SM_<Name> at Location / Yaw (degrees) / Scale, keeping its materials. */
	FLevelKitPart Part(const TCHAR* Name, const FVector& Location, double Yaw = 0.0, const FVector& Scale = FVector::OneVector, bool bCollision = true);

	/** World-aligned materials over kit textures (SlumsBiome R3). */
	struct FMaterials
	{
		UMaterialInterface* Street = nullptr;
		UMaterialInterface* Tiles = nullptr;
		UMaterialInterface* Pattern = nullptr;
		UMaterialInterface* Plaster = nullptr;
		UMaterialInterface* Concrete = nullptr;
	};

	/** M_LevelTheme_Textured and its instances. */
	FMaterials MakeMaterials();

	/** DA_TileStyle_Slums: streets on the floors, plaster on the walls. */
	ULevelTileStyle* MakeStyle(const FMaterials& Materials);
}

#endif
