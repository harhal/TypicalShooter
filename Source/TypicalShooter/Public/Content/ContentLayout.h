// The folder layout of Content (ContentLayout R1-R3, Docs/ContentLayout.md): /Game/<Domain>/<Type>/<Tier|Common>/
// <Biome|Common>/<Room|Common>/<Asset>. The type comes from the asset name's prefix, so generators only say where an
// asset belongs (its scope) and how it is named.

#pragma once

#include "CoreMinimal.h"

namespace ContentLayout
{
	/** The folder of a scope level that is shared (not of one tier / biome / room). */
	inline const TCHAR* Common = TEXT("Common");
	/** The domain of level content: rooms, biomes, the run, maps. */
	inline const TCHAR* Levels = TEXT("Levels");
	inline const TCHAR* Enemies = TEXT("Enemies");
	/** Items: their blueprints, loot templates / modifiers / rarities / tables, icons. */
	inline const TCHAR* Items = TEXT("Items");
	/** HUD widgets, fonts, UI textures and materials. */
	inline const TCHAR* UserInterface = TEXT("UI");
	/** Characters shared by the player and humanoid enemies: meshes, animations, rigs, anim sets. */
	inline const TCHAR* Characters = TEXT("Characters");
	inline const TCHAR* Weapons = TEXT("Weapons");
	inline const TCHAR* Input = TEXT("Input");
	/** Gameplay framework blueprints: game mode, player controller. */
	inline const TCHAR* Framework = TEXT("Framework");
	/** Template prototyping meshes and grid materials (grey box). */
	inline const TCHAR* Prototyping = TEXT("Prototyping");
	/** Bought packs, each in ThirdParty/<Pack> with its own structure. */
	inline const TCHAR* ThirdParty = TEXT("ThirdParty");

	/** Where an asset belongs: tier folder (Tier1-3, Finale), biome, room; Common where it is shared. */
	struct FScope
	{
		FString Tier = Common;
		FString Biome = Common;
		FString Room = Common;
	};

	/** Tier1 / Tier2 / Tier3, Finale for the finale's tier (RunBiomeCatalogue::FinaleTier). */
	TYPICALSHOOTER_API FString GetTierFolder(int32 Tier);

	/** The type folder of a level asset by its name's prefix (DA_TileSet_ → TileSets, BP_ → Prefabs…); empty if unknown. */
	TYPICALSHOOTER_API FString GetLevelsType(const FString& AssetName);

	/** /Game/<Domain>/<Type>/<Tier>/<Biome>/<Room>. */
	TYPICALSHOOTER_API FString GetFolder(const TCHAR* Domain, const FString& Type, const FScope& Scope);

	/** GetFolder(Domain, Type, FScope()): /Game/<Domain>/<Type>/Common/Common/Common. */
	TYPICALSHOOTER_API FString GetSharedFolder(const TCHAR* Domain, const FString& Type);

	/** GetSharedFolder(Domain, Type) / AssetName. */
	TYPICALSHOOTER_API FString GetSharedPath(const TCHAR* Domain, const FString& Type, const FString& AssetName);

	/** The package of a level asset: /Game/Levels/<GetLevelsType(Name)>/<Tier>/<Biome>/<Room>/<Name>. */
	TYPICALSHOOTER_API FString GetLevelsPath(const FScope& Scope, const FString& AssetName);

	/** The scope of a shared grey / test level asset: a grey style (DA_ArenaStyle_Ritual) and its set
	 *  (DA_TileSet_ArenaStyle_Ritual) in their room Common/Common/Arena_Ritual; the test biome (DA_Biome_Test,
	 *  DA_Theme_TestHalls) in Common/Test/Common; anything else in Common/Common/Common. */
	TYPICALSHOOTER_API FScope GetGreyScope(const FString& AssetName);

	/** GetLevelsPath(GetGreyScope(Name), Name). */
	TYPICALSHOOTER_API FString GetGreyPath(const FString& AssetName);

	/** Package → object path: /Game/A/B → /Game/A/B.B. */
	TYPICALSHOOTER_API FString ToObjectPath(const FString& PackagePath);
}
