// Content of the slums biome (SlumsBiome), shared by its ApplyLevelGenContent steps: paths, materials, kit meshes.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "LevelGen/GreyBox/LevelKitPart.h"

class UMaterialInterface;
class ULevelBiome;
class ULevelTile;
class ULevelTileSet;
class ULevelTileStyle;
enum class ELevelRoomKind : uint8;
enum class ELevelTileRole : uint8;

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

	/** Prefab blueprints: /Game/LevelGen/Slums/Prefabs. */
	FString PrefabFolder();

	/** DA_Tile_Slums_<Name> of Role. */
	const ULevelTile* MakeTile(const FString& Name, ELevelTileRole Role, UClass* Prefab, float Weight = 1.f, const TArray<ELevelRoomKind>& Kinds = {});

	/** Floors, ramp, walls, doorway, stripes, chamfer (SlumsBiome R4). */
	void AddStructureTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles);

	/** Wall / corner decor, corridor niches, a wall niche, spawn and reward points (SlumsBiome R4). */
	void AddDecorTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles);

	/** Room cores: kiosk, garage stash, workshop, junkyard, sewer outfall — the grey cores dressed (SlumsBiome R5). */
	void AddCoreTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles);

	/** DA_Biome_Slums over the test halls' rooms: the slums set and style, every room style overridden to slums materials. */
	ULevelBiome* MakeBiome(const ULevelTileSet& Set, const ULevelTileStyle& Style, const FMaterials& Materials);

	/** DA_Run_Default: the first level in the slums only, the slums among the biomes of the others. */
	bool PutIntoRun(const ULevelBiome& Biome);

	/** Lvl_SlumsWorkshop: a style preview of the set and a tile preview per tile; errors counted. */
	bool MakeWorkshop(const ULevelTileSet& Set, const ULevelTileStyle& Style, int32& Errors);
}

#endif
