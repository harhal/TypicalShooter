// Content of the run's biomes (RunBiomes R3, R4), made by -run=ApplyBiomesContent: a folder per room
// style (Content/RoomStyles/<Kind>/<Style>) and per biome (Content/Biomes/<Biome>). Every asset is made only when its
// package does not exist yet: what is there is loaded and left as it is, so hand edits stay.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "Run/RunBiomeCatalogue.h"
#include "UI/Style/HudAssetPackages.h"

class ULevelTileSet;
class URunDefinition;

namespace BiomeContent
{
	/** The asset at PackagePath: loaded if its package exists (bCreated = false), else made (not saved yet). */
	UObject* LoadOrCreate(const FString& PackagePath, UClass* Class, bool& bCreated);

	template <typename T>
	T* LoadOrCreate(const FString& PackagePath, bool& bCreated)
	{
		return Cast<T>(LoadOrCreate(PackagePath, T::StaticClass(), bCreated));
	}

	/** Blueprint Folder/Name of Parent, made once; Parent itself if no blueprint can derive from it. */
	UClass* LoadOrCreateChildPrefab(const FString& Folder, const FString& Name, UClass* Parent);

	/** /Game/RoomStyles/<Corridors|Arenas|Shops|RewardRooms|Elevators>/<Name>. */
	FString GetStyleFolder(const RunBiomeCatalogue::FStyle& Style);
	/** DA_<Corridor|Arena|Shop|RewardRoom|Elevator>Style_<Name>. */
	FString GetStyleAssetName(const RunBiomeCatalogue::FStyle& Style);
	/** The package of the style asset. */
	FString GetStylePath(const RunBiomeCatalogue::FStyle& Style);

	/** /Game/Biomes/<Name>. */
	FString GetBiomeFolder(const RunBiomeCatalogue::FBiome& Biome);
	/** /Game/Biomes/<Name>/DA_Biome_<Name>. */
	FString GetBiomePath(const RunBiomeCatalogue::FBiome& Biome);

	/** Every biome of the catalogue and the finale: DA_Biome_, DA_Theme_, Materials/MI_<Name>_Surface. Run after MakeStyles. */
	bool MakeBiomes();

	/** DA_Run_Default (R5): the catalogue's levels (RunBiomeCatalogue::MakeLevels) over the biomes, DA_Layout_Default. */
	bool MakeRun();

	/** The run's finale (R10), only what is missing: Boardroom, DA_Layout_Finale, its boss BP_Boss_Finale. */
	void MakeFinale(URunDefinition& Run);

	/** Every style of the catalogue: its folder with prefabs, tiles, set and style asset. Returns false on errors. */
	bool MakeStyles();

	/** The style's tile set DA_TileSet_<Style>: Base's roles and slot objects, each tile (not cores / structures) and slot
	 *  object an own copy with an own prefab. */
	ULevelTileSet* MakeStyleSet(const RunBiomeCatalogue::FStyle& Style, const ULevelTileSet& Base);
}

#endif
