// Content of the run's biomes (RunBiomes R3, R4), made by -run=ApplyBiomesContent: each room style's and biome's assets
// in their scope of the content layout (ContentLayout, Docs/ContentLayout.md): /Game/Levels/<Type>/<Tier>/<Biome|Common>/
// <Kind>_<Style> for a style (a biome's signature style under the biome, a tier's shared one under Common),
// /Game/Levels/<Type>/<Tier>/<Biome>/Common for a biome. Every asset is made only when its
// package does not exist yet: what is there is loaded and left as it is, so hand edits stay.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "Content/ContentLayout.h"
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

	/** The style's scope: its tier, the biome it is the signature style of (else Common), room <Kind>_<Name>. */
	ContentLayout::FScope GetStyleScope(const RunBiomeCatalogue::FStyle& Style);
	/** The package of one of the style's assets (its type from the name). */
	FString GetStyleAssetPath(const RunBiomeCatalogue::FStyle& Style, const FString& AssetName);
	/** DA_<Corridor|Arena|Shop|RewardRoom|Elevator>Style_<Name>. */
	FString GetStyleAssetName(const RunBiomeCatalogue::FStyle& Style);
	/** The package of the style asset. */
	FString GetStylePath(const RunBiomeCatalogue::FStyle& Style);

	/** The biome's scope: its tier, its name, room Common. */
	ContentLayout::FScope GetBiomeScope(const RunBiomeCatalogue::FBiome& Biome);
	/** The package of one of the biome's assets (DA_Theme_, MI_<Name>_Surface…). */
	FString GetBiomeAssetPath(const RunBiomeCatalogue::FBiome& Biome, const FString& AssetName);
	/** Its DA_Biome_<Name>. */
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
