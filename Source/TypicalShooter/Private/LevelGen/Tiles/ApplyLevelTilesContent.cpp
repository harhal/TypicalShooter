// ApplyLevelGenContent: tiles, a tile set and tile styles from the grey box biomes, the tile workshop map (LevelTiles R9).

#include "TypicalShooter.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyCores.h"
#include "LevelGen/GreyBox/LevelGreyProp.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"
#include "LevelGen/GreyBox/LevelGreyWallNiche.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelGrate.h"
#include "LevelGen/Rooms/LevelRailing.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilesContentImpl
{
	const TCHAR* FoundryPath = TEXT("/Game/LevelGen/Test/DA_Biome_Foundry.DA_Biome_Foundry");
	const TCHAR* WorkshopPath = TEXT("/Game/LevelGen/Lvl_TileWorkshop");
	/** Workshop layout: style previews side by side, tile previews in a row in front of them. */
	const FVector FoundryOffset(0.0, 9000.0, 0.0);
	const FVector TileRowStart(-6000.0, -3000.0, 0.0);
	const FVector TileStep(0.0, 1600.0, 0.0);

	FString AssetPath(const FString& Name)
	{
		return FString::Printf(TEXT("%s/Tiles/%s"), LevelGenContent::Root, *Name);
	}

	/** Tile name from its prefab: BP_GreyRoom_Floor_BigArena -> Floor_BigArena, BP_GreyNiche_Lamp -> Niche_Lamp. */
	FString TileName(const TSoftClassPtr<AActor>& Prefab)
	{
		FString Name = Prefab.GetAssetName();
		Name.RemoveFromEnd(TEXT("_C"));
		Name.RemoveFromStart(TEXT("BP_GreyRoom_"));
		Name.RemoveFromStart(TEXT("BP_Grey"));
		Name.RemoveFromStart(TEXT("BP_"));
		return Name;
	}

	ULevelTile* MakeTile(const FString& Name, const ELevelTileRole Role, const TSoftClassPtr<AActor>& Prefab, const TArray<ELevelRoomKind>& Kinds = {})
	{
		ULevelTile* Tile = HudAssetPackages::FindOrCreate<ULevelTile>(AssetPath(TEXT("DA_Tile_") + Name));
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		Tile->Weight = 1.f;
		Tile->RoomKinds = Kinds;
		Tile->Layers = 0;
		HudAssetPackages::Save(*Tile);
		return Tile;
	}

	/** A tile per grey box piece of the biome: the room kind floors grouped by prefab, the niches, railing and grate. */
	TArray<TObjectPtr<const ULevelTile>> MakeTiles(const FLevelRoomsBiome& Rooms)
	{
		TArray<TObjectPtr<const ULevelTile>> Tiles;
		Tiles.Add(MakeTile(TileName(Rooms.Floor), ELevelTileRole::Floor, Rooms.Floor));
		TMap<FSoftObjectPath, TArray<ELevelRoomKind>> KindFloors;
		for (const FLevelRoomFloor& Floor : Rooms.KindFloors)
		{
			KindFloors.FindOrAdd(Floor.Prefab.ToSoftObjectPath()).Add(Floor.Kind);
		}
		for (const TPair<FSoftObjectPath, TArray<ELevelRoomKind>>& Floor : KindFloors)
		{
			const TSoftClassPtr<AActor> Prefab(Floor.Key);
			Tiles.Add(MakeTile(TileName(Prefab), ELevelTileRole::Floor, Prefab, Floor.Value));
		}
		const TPair<ELevelTileRole, const TSoftClassPtr<AActor>*> Pieces[] = {{ELevelTileRole::Ramp, &Rooms.Ramp},
			{ELevelTileRole::Wall, &Rooms.Wall}, {ELevelTileRole::Doorway, &Rooms.Doorway}, {ELevelTileRole::Stripe, &Rooms.Stripe},
			{ELevelTileRole::DoorStripe, &Rooms.DoorStripe}, {ELevelTileRole::Chamfer, &Rooms.Chamfer}};
		for (const TPair<ELevelTileRole, const TSoftClassPtr<AActor>*>& Piece : Pieces)
		{
			Tiles.Add(MakeTile(TileName(*Piece.Value), Piece.Key, *Piece.Value));
		}
		for (const TSoftClassPtr<AActor>& Niche : Rooms.CorridorWallDecor)
		{
			Tiles.Add(MakeTile(TileName(Niche), ELevelTileRole::Niche, Niche));
		}
		Tiles.Add(MakeTile(TEXT("Railing"), ELevelTileRole::Railing, TSoftClassPtr<AActor>(ALevelRailing::StaticClass())));
		Tiles.Add(MakeTile(TEXT("Grate"), ELevelTileRole::Grate, TSoftClassPtr<AActor>(ALevelGrate::StaticClass())));
		// Wall niches with a trigger slot: arena walls (PuzzleSlots R6, R14), walls near reward rooms off corridors (A7).
		Tiles.Add(MakeTile(TEXT("WallNiche"), ELevelTileRole::WallNiche, TSoftClassPtr<AActor>(ALevelGreyWallNiche::StaticClass())));
		return Tiles;
	}

	/** A grey core of the catalogue as a core tile: DA_Core_<Name> (LevelGenerationRules B1). */
	const ULevelTile* MakeCore(const FLevelGreyCoreEntry& Entry)
	{
		ULevelCoreTile* Core = HudAssetPackages::FindOrCreate<ULevelCoreTile>(AssetPath(FString(TEXT("DA_Core_")) + Entry.Name));
		Core->Prefab = Entry.Class;
		Core->Weight = 1.f;
		Core->RoomKinds = Entry.Kinds;
		Core->Layers = 0;
		Core->Footprint = Entry.Footprint;
		Core->bAllowsDoorCells = Entry.bAllowsDoorCells;
		Core->Styles.Reset();
		if (Entry.Style)
		{
			const FString Path = FString::Printf(TEXT("/Game/LevelGen/Run/%s.%s"), Entry.Style, Entry.Style);
			if (const ULevelArenaStyle* Style = LoadObject<ULevelArenaStyle>(nullptr, *Path))
			{
				Core->Styles.Add({Style, 1.f});
			}
			else
			{
				UE_LOG(LogTypicalShooter, Warning, TEXT("ApplyLevelGenContent: no arena style %s for core %s"), *Path, Entry.Name);
			}
		}
		HudAssetPackages::Save(*Core);
		return Core;
	}

	/** A grey prop as a tile of Role (decor of rooms and corridors, corner decor: LevelGenerationRules B11). */
	const ULevelTile* MakePropTile(const FString& Name, const ELevelTileRole Role, const FVector& Size)
	{
		const TSoftClassPtr<AActor> Prefab(LevelGenContent::MakePrefab<ALevelGreyProp>(TEXT("BP_Grey") + Name, [&Size](ALevelGreyProp& Prop)
		{
			Prop.Size = Size;
		}));
		return MakeTile(Name, Role, Prefab);
	}

	/** Stage B tiles (LevelGenerationRules B1, B4a, B11): point tiles, room decor, corner decor, the grey cores. */
	void AddStageBTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		Tiles.Add(MakeTile(TEXT("SpawnHatch"), ELevelTileRole::SpawnPoint, TSoftClassPtr<AActor>(ALevelGreySpawnHatch::StaticClass())));
		Tiles.Add(MakeTile(TEXT("RewardPodium"), ELevelTileRole::RewardPoint, TSoftClassPtr<AActor>(ALevelGreyRewardPodium::StaticClass())));
		Tiles.Add(MakePropTile(TEXT("Decor_Locker"), ELevelTileRole::Decor, FVector(60.0, 120.0, 180.0)));
		Tiles.Add(MakePropTile(TEXT("Corner_Pipe"), ELevelTileRole::CornerDecor, FVector(50.0, 50.0, 400.0)));
		for (const FLevelGreyCoreEntry& Entry : LevelGreyCores::GetCatalogue())
		{
			Tiles.Add(MakeCore(Entry));
		}
	}

	/** A style holding Theme; Theme itself is cleared so the style is the one place to edit. */
	ULevelTileStyle* MoveToStyle(const FString& Name, FLevelVisualTheme& Theme)
	{
		ULevelTileStyle* Style = HudAssetPackages::FindOrCreate<ULevelTileStyle>(AssetPath(TEXT("DA_TileStyle_") + Name));
		Style->Theme = Theme;
		Theme = FLevelVisualTheme();
		HudAssetPackages::Save(*Style);
		return Style;
	}

	void StyleArenas(const FLevelRoomsBiome& Rooms, TSet<const ULevelArenaStyle*>& Done)
	{
		for (const TArray<FLevelArenaStyleEntry>* Entries : {&Rooms.BigArenaStyles, &Rooms.SmallArenaStyles, &Rooms.NormalRoomStyles,
			&Rooms.ShopStyles, &Rooms.RewardRoomStyles})
		{
			for (const FLevelArenaStyleEntry& Entry : *Entries)
			{
				if (Entry.Style && !Done.Contains(Entry.Style))
				{
					Done.Add(Entry.Style);
					ULevelArenaStyle* Arena = const_cast<ULevelArenaStyle*>(Entry.Style.Get());
					FString Name = Arena->GetName();
					Name.RemoveFromStart(TEXT("DA_"));
					Arena->TileStyle = MoveToStyle(Name, Arena->Theme);
					HudAssetPackages::Save(*Arena);
				}
			}
		}
	}

	void LogIssues(const UObject& Asset, const TArray<FLevelTileIssue>& Issues, int32& Errors)
	{
		for (const FLevelTileIssue& Issue : Issues)
		{
			const bool bError = Issue.Severity == ELevelTileIssueSeverity::Error;
			Errors += bError ? 1 : 0;
			if (bError)
			{
				UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s: %s"), *Asset.GetName(), *Issue.Message);
			}
			else
			{
				UE_LOG(LogTypicalShooter, Warning, TEXT("ApplyLevelGenContent: %s: %s"), *Asset.GetName(), *Issue.Message);
			}
		}
	}

	template <typename T>
	T* Spawn(UWorld& World, const FVector& Location, const FString& Label)
	{
		T* Actor = World.SpawnActor<T>(T::StaticClass(), FTransform(Location));
		Actor->SetActorLabel(Label);
		return Actor;
	}

	/** Both biomes in style previews, a tile preview per tile of the set (checked; errors counted). */
	bool MakeWorkshop(const ULevelTileSet& Set, const ULevelBiome& Halls, const ULevelBiome& Foundry, int32& Errors)
	{
		UWorld* World = LevelGenContent::CreateMap(WorkshopPath, FVector::ZeroVector);
		Spawn<ALevelStylePreview>(*World, FVector::ZeroVector, TEXT("StylePreview_TestHalls"))->Biome = &Halls;
		Spawn<ALevelStylePreview>(*World, FoundryOffset, TEXT("StylePreview_Foundry"))->Biome = &Foundry;
		for (int32 Index = 0; Index < Set.Tiles.Num(); ++Index)
		{
			const ULevelTile* Tile = Set.Tiles[Index];
			ALevelTilePreview* Preview = Spawn<ALevelTilePreview>(*World, TileRowStart + TileStep * Index, TEXT("TilePreview_") + Tile->GetName());
			Preview->Tile = Tile;
			Preview->Set = &Set;
			Preview->RoomKind = Tile->RoomKinds.IsEmpty() ? ELevelRoomKind::Corridor : Tile->RoomKinds[0];
		}
		// A copy: rebuilt previews spawn their pieces into the level.
		const TArray<TObjectPtr<AActor>> Actors = World->PersistentLevel->Actors;
		for (AActor* Actor : Actors)
		{
			if (Actor && (Actor->IsA<ALevelStylePreview>() || Actor->IsA<ALevelTilePreview>()))
			{
				// Properties were set after spawning: build them again.
				Actor->RerunConstructionScripts();
			}
			if (const ALevelTilePreview* Preview = Cast<ALevelTilePreview>(Actor))
			{
				for (const FString& Issue : Preview->Issues)
				{
					UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: workshop %s: %s"), *Preview->GetActorLabel(), *Issue);
				}
			}
		}
		const bool bSaved = LevelGenContent::SaveMap(*World);
		World->DestroyWorld(false);
		return bSaved;
	}
}

bool LevelTilesContent::Apply(ULevelBiome& Halls)
{
	using namespace LevelTilesContentImpl;
	ULevelBiome* Foundry = LoadObject<ULevelBiome>(nullptr, FoundryPath);
	if (!Foundry)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no biome %s"), FoundryPath);
		return false;
	}
	ULevelTileSet* Set = HudAssetPackages::FindOrCreate<ULevelTileSet>(AssetPath(TEXT("DA_TileSet_GreyRooms")));
	Set->Tiles = MakeTiles(Halls.Rooms);
	AddStageBTiles(Set->Tiles);
	HudAssetPackages::Save(*Set);

	TSet<const ULevelArenaStyle*> Arenas;
	for (ULevelBiome* Biome : {&Halls, Foundry})
	{
		Biome->Rooms.TileSet = Set;
		StyleArenas(Biome->Rooms, Arenas);
	}
	Halls.Style = MoveToStyle(TEXT("TestHalls"), Halls.Theme);
	Foundry->Style = MoveToStyle(TEXT("Foundry"), Foundry->Theme);
	HudAssetPackages::Save(Halls);
	HudAssetPackages::Save(*Foundry);

	int32 Errors = 0;
	LogIssues(*Set, LevelTileValidation::CheckSet(*Set), Errors);
	for (const ULevelTileStyle* Style : {Halls.Style.Get(), Foundry->Style.Get()})
	{
		LogIssues(*Style, LevelTileValidation::CheckStyle(*Style), Errors);
	}
	const bool bWorkshop = MakeWorkshop(*Set, Halls, *Foundry, Errors);
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: %d tiles in %s, %d arena tile styles, %d errors"), Set->Tiles.Num(),
		*Set->GetName(), Arenas.Num(), Errors);
	return bWorkshop && Errors == 0;
}

#endif
