// Shared helpers of the level generation content commandlet (editor only): grey box prefab blueprints, maps.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UI/Style/HudAssetPackages.h"

namespace LevelGenContent
{
	inline const TCHAR* Root = TEXT("/Game/LevelGen");

	/** A blueprint of Parent under Folder (default: GreyBox/), compiled; Configure sets its class defaults. */
	template <typename T>
	UClass* MakePrefab(const FString& Name, TFunctionRef<void(T&)> Configure, const FString& Folder = FString())
	{
		const FString PackagePath = Folder.IsEmpty() ? FString::Printf(TEXT("%s/GreyBox/%s"), Root, *Name) : Folder / Name;
		UPackage* Package = CreatePackage(*PackagePath);
		Package->FullyLoad();
		UBlueprint* Blueprint = FindObject<UBlueprint>(Package, *Name);
		if (!Blueprint)
		{
			Blueprint = FKismetEditorUtilities::CreateBlueprint(T::StaticClass(), Package, FName(*Name), BPTYPE_Normal);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Configure(*CastChecked<T>(Blueprint->GeneratedClass->GetDefaultObject()));
		HudAssetPackages::Save(*Blueprint);
		return Blueprint->GeneratedClass;
	}

	/** Sky, lights, a navmesh bounds volume around NavCenter, a player start. */
	void AddEnvironment(UWorld& World, const FVector& NavCenter);

	bool SaveMap(UWorld& World);

	/** A new editor map at Path with the environment (overwrites the file when saved); destroy it with DestroyWorld. */
	UWorld* CreateMap(const TCHAR* Path, const FVector& NavCenter);

	/** Creates the map at Path once (environment + a BuilderClass actor); then Configure on its builders and saves. */
	bool MakeMap(const TCHAR* Path, UClass* BuilderClass, const FVector& NavCenter, TFunctionRef<bool(AActor&)> Configure);
}

class ULevelBiome;
class URunDefinition;

namespace LevelRoomsContent
{
	/** Fills Biome.Rooms (grey box pieces, arena waves, boss stub) and saves it. */
	void FillBiome(ULevelBiome& Biome);

	/** Creates / updates the map Lvl_Rooms: its builder plays Run (none = Biome alone). */
	bool MakeMap(ULevelBiome& Biome, const URunDefinition* Run);
}

namespace RunContent
{
	/**
	 * Over the test biome (its Rooms filled): the theme material, themes, three arena styles with grey box decor, a
	 * second biome and DA_Run_Default (Run R18). Returns the run, nullptr on failure.
	 */
	const URunDefinition* Apply(ULevelBiome& Biome);
}

namespace LevelTilesContent
{
	/**
	 * Over the test biome and the foundry (LevelTiles R9): a tile per grey box piece of the biome (Tiles/DA_Tile_*), the set
	 * DA_TileSet_GreyRooms on both biomes, tile styles from the biomes' and arena styles' themes (their inline themes
	 * cleared), and the map Lvl_TileWorkshop with both style previews and a tile preview per tile (regenerated each run).
	 */
	bool Apply(ULevelBiome& Halls);
}

namespace SlumsContent
{
	/** The slums biome (SlumsBiome R7): materials, style, tiles, DA_Biome_Slums, the run's first level, Lvl_SlumsWorkshop. */
	bool Apply();
}

struct FLevelRoomsBiome;
class UMaterialInterface;

namespace ArenaPuzzlesContent
{
	/** Puzzle trigger prefabs (idle = Decor, counted = Lit) and the puzzle prefab (lamp size) into Rooms. */
	void Fill(FLevelRoomsBiome& Rooms, UMaterialInterface* Decor, UMaterialInterface* Lit);
}

#endif
