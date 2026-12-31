// Shared test biome (BiomeSettings R5): every room kind has a style, all styles share one tile set of plain static mesh
// pieces for the base roles; tests change a role's prefab, add tiles or swap the arena style.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelParamsTestDefaults.h"
#include "LevelTileTestActors.h"
#include "LevelTileTestPieces.h"
#include "TileTestContent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelRewardContainers.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"

namespace LevelBiomeTest
{
	/** A tile for a group of a set. */
	struct FTile
	{
		ELevelTileRole Role = ELevelTileRole::Floor;
		TSoftClassPtr<ALevelTileActor> Class;
		float Weight = 1.f;
	};

	inline FTile MakeTile(const ELevelTileRole Role, const TSoftClassPtr<ALevelTileActor>& Class, const float Weight = 1.f)
	{
		return {Role, Class, Weight};
	}

	/** The roles every room is built of. */
	inline TArray<ELevelTileRole> GetBaseRoles()
	{
		return {ELevelTileRole::Floor, ELevelTileRole::Elevator, ELevelTileRole::Wall, ELevelTileRole::Cover,
			ELevelTileRole::Pillar, ELevelTileRole::ChamferCorner, ELevelTileRole::ChamferHalf, ELevelTileRole::SpawnPoint, ELevelTileRole::Door,
			ELevelTileRole::ElevatorCab, ELevelTileRole::RewardPoint, ELevelTileRole::Shop};
	}

	/** The plain prefab of a role: the roles whose actor does something have theirs, the rest is a plain piece. */
	inline TSoftClassPtr<ALevelTileActor> GetPlainPrefab(const ELevelTileRole Role)
	{
		if (Role == ELevelTileRole::SpawnPoint)
		{
			return TSoftClassPtr<ALevelTileActor>(ALevelTileTestSpawnHatch::StaticClass());
		}
		if (Role == ELevelTileRole::RewardPoint)
		{
			return TSoftClassPtr<ALevelTileActor>(ALevelTileTestRewardPodium::StaticClass());
		}
		if (Role == ELevelTileRole::Shop)
		{
			return TSoftClassPtr<ALevelTileActor>(ALevelTileTestShop::StaticClass());
		}
		if (LevelTiles::GetPrefabClass(Role) == ALevelTileActor::StaticClass())
		{
			return TSoftClassPtr<ALevelTileActor>(ALevelTileTestPiece::StaticClass());
		}
		// The look and behaviour of a door, a cover, an offer... are its blueprint's.
		return TSoftClassPtr<ALevelTileActor>(TileTestContent::GetPrefab(Role));
	}

	inline ULevelSlotObject* MakeSlotObject(const ELevelSlotKind Kind, UClass* Prefab = nullptr)
	{
		ULevelSlotObject* Object = NewObject<ULevelSlotObject>();
		Object->Kind = Kind;
		Object->Prefab = Prefab ? Prefab : TileTestContent::GetSlotPrefab(Kind);
		return Object;
	}

	/** The grey object of every kind. */
	inline void AddSlotObjects(ULevelTileSet& Set)
	{
		for (const ELevelSlotKind Kind : TEnumRange<ELevelSlotKind>())
		{
			Set.AddSlotObject(MakeSlotObject(Kind));
		}
	}

	/** A tile per base role (the role's plain prefab unless Prefabs gives one), then Extra. */
	inline ULevelTileSet* MakeSet(const TMap<ELevelTileRole, TSoftClassPtr<ALevelTileActor>>& Prefabs = {}, const TArray<FTile>& Extra = {})
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		for (const ELevelTileRole Role : GetBaseRoles())
		{
			const TSoftClassPtr<ALevelTileActor>* Prefab = Prefabs.Find(Role);
			Set->AddTile(Role, Prefab ? *Prefab : GetPlainPrefab(Role));
		}
		for (const FTile& Tile : Extra)
		{
			Set->AddTile(Tile.Role, Tile.Class, Tile.Weight);
		}
		AddSlotObjects(*Set);
		return Set;
	}

	template <typename T>
	T* MakeStyle(const ULevelTileSet* Set)
	{
		T* Style = LevelParamsTest::MakeStyle<T>();
		Style->TileSet = Set;
		return Style;
	}

	/** Tile added to Style alone (a core, an exit): its set becomes a copy of the old one plus the tile. */
	inline void AddToStyle(const ULevelRoomStyle& Style, const ELevelTileRole Role, const TSoftClassPtr<ALevelTileActor>& Class)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		if (Style.TileSet)
		{
			Set->Roles = Style.TileSet->Roles;
			Set->SlotObjects = Style.TileSet->SlotObjects;
		}
		Set->AddTile(Role, Class);
		const_cast<ULevelRoomStyle&>(Style).TileSet = Set;
	}

	/** Style alone gets Prefab as the only tile of Role. */
	inline void ReplaceTile(const ULevelRoomStyle& Style, const ELevelTileRole Role, UClass* Prefab)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		Set->Roles = Style.TileSet->Roles;
		Set->SlotObjects = Style.TileSet->SlotObjects;
		Set->Roles.RemoveAll([Role](const FLevelTileSetRole& Group) { return Group.Role == Role; });
		Set->AddTile(Role, TSoftClassPtr<ALevelTileActor>(Prefab));
		const_cast<ULevelRoomStyle&>(Style).TileSet = Set;
	}

	/** Style alone gets Prefab as the only slot object of Kind. */
	inline void ReplaceSlotObject(const ULevelRoomStyle& Style, const ELevelSlotKind Kind, UClass* Prefab)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		Set->Roles = Style.TileSet->Roles;
		Set->SlotObjects = Style.TileSet->SlotObjects;
		Set->SlotObjects.RemoveAll([Kind](const FLevelSlotObjectEntry& Entry) { return Entry.Object && Entry.Object->Kind == Kind; });
		Set->AddSlotObject(MakeSlotObject(Kind, Prefab));
		const_cast<ULevelRoomStyle&>(Style).TileSet = Set;
	}

	/** Style alone loses its tiles of Role. */
	inline void RemoveTiles(const ULevelRoomStyle& Style, const ELevelTileRole Role)
	{
		ULevelTileSet* Set = NewObject<ULevelTileSet>();
		Set->Roles = Style.TileSet->Roles;
		Set->SlotObjects = Style.TileSet->SlotObjects;
		Set->Roles.RemoveAll([Role](const FLevelTileSetRole& Group) { return Group.Role == Role; });
		const_cast<ULevelRoomStyle&>(Style).TileSet = Set;
	}

	/** The elevator style gets a set of its own with the plain exit, unless its set has an Exit tile. */
	inline void EnsureExit(const ULevelBiome& Biome)
	{
		const ULevelElevatorStyle* Style = Biome.Rooms.ElevatorStyle;
		if (Style && !(Style->TileSet && Style->TileSet->FindRole(ELevelTileRole::Exit)))
		{
			AddToStyle(*Style, ELevelTileRole::Exit, GetPlainPrefab(ELevelTileRole::Exit));
		}
	}

	/** The boss arena style gets a set of its own with a core, the arena's shape (ArenaCores R1), unless its set has one. */
	inline void EnsureBossCore(const ULevelBiome& Biome)
	{
		const ULevelBossArenaStyle* Style = Biome.Rooms.BossArenaStyle;
		if (Style && !(Style->TileSet && Style->TileSet->FindRole(ELevelTileRole::Core)))
		{
			AddToStyle(*Style, ELevelTileRole::Core, ALevelTileTestArenaCore::StaticClass());
		}
	}

	/** The boss gives out a container of his own, every other place the test container. */
	inline ULevelRewardContainers* MakeRewardContainers()
	{
		ULevelRewardContainers* Containers = NewObject<ULevelRewardContainers>();
		const FLevelContainerEntry Entry{TSoftClassPtr<AItemsContainer>(ALevelTileTestContainer::StaticClass()), 1.f};
		Containers->BigArena = Containers->SmallArena = Containers->Upgraded = Containers->RewardRoom = {Entry};
		Containers->Boss = {{TSoftClassPtr<AItemsContainer>(ALevelTileTestBossContainer::StaticClass()), 1.f}};
		return Containers;
	}

	/** One arena style in both arena lists, a style per other kind, all on Set (none = MakeSet()); the elevators' has an exit. */
	inline ULevelBiome* MakeBiome(const ULevelTileSet* Set = nullptr)
	{
		Set = Set ? Set : MakeSet();
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		Biome->Rooms.CorridorStyle = MakeStyle<ULevelCorridorStyle>(Set);
		Biome->Rooms.ElevatorStyle = MakeStyle<ULevelElevatorStyle>(Set);
		Biome->Rooms.ShopStyle = MakeStyle<ULevelShopStyle>(Set);
		Biome->Rooms.RewardRoomStyle = MakeStyle<ULevelRoomStyle>(Set);
		const ULevelArenaStyle* Arena = MakeStyle<ULevelArenaStyle>(Set);
		Biome->Rooms.SmallArenaStyles = {{Arena, 1.f}};
		Biome->Rooms.BigArenaStyles = {{Arena, 1.f}};
		Biome->Rooms.BossArenaStyle = MakeStyle<ULevelBossArenaStyle>(Set);
		Biome->RewardContainers = MakeRewardContainers();
		EnsureExit(*Biome);
		EnsureBossCore(*Biome);
		return Biome;
	}

	/** Every distinct style of the biome. */
	inline TArray<ULevelRoomStyle*> GetStyles(const ULevelBiome& Biome)
	{
		TArray<ULevelRoomStyle*> Styles;
		auto Add = [&Styles](const ULevelRoomStyle* Style)
		{
			if (Style)
			{
				Styles.AddUnique(const_cast<ULevelRoomStyle*>(Style));
			}
		};
		Add(Biome.Rooms.CorridorStyle);
		Add(Biome.Rooms.ElevatorStyle);
		Add(Biome.Rooms.ShopStyle);
		Add(Biome.Rooms.RewardRoomStyle);
		Add(Biome.Rooms.BossArenaStyle);
		for (const TArray<FLevelArenaStyleEntry>* List : {&Biome.Rooms.SmallArenaStyles, &Biome.Rooms.BigArenaStyles})
		{
			for (const FLevelArenaStyleEntry& Entry : *List)
			{
				Add(Entry.Style);
			}
		}
		return Styles;
	}

	/** The biome's (first) arena style, to change. */
	inline ULevelArenaStyle& GetArenaStyle(const ULevelBiome& Biome)
	{
		return *const_cast<ULevelArenaStyle*>(Biome.Rooms.SmallArenaStyles[0].Style.Get());
	}

	inline ULevelBossArenaStyle& GetBossArenaStyle(const ULevelBiome& Biome)
	{
		return *const_cast<ULevelBossArenaStyle*>(Biome.Rooms.BossArenaStyle.Get());
	}

	inline ULevelShopStyle& GetShopStyle(const ULevelBiome& Biome)
	{
		return *const_cast<ULevelShopStyle*>(Biome.Rooms.ShopStyle.Get());
	}

	inline ULevelElevatorStyle& GetElevatorStyle(const ULevelBiome& Biome)
	{
		return *const_cast<ULevelElevatorStyle*>(Biome.Rooms.ElevatorStyle.Get());
	}

	inline ULevelCorridorStyle& GetCorridorStyle(const ULevelBiome& Biome)
	{
		return *const_cast<ULevelCorridorStyle*>(Biome.Rooms.CorridorStyle.Get());
	}

	/** Every arena of the biome fights one wave of one Class enemy. */
	inline ULevelEncounter* SetOneEnemyEncounter(const ULevelBiome& Biome, const TSubclassOf<AEnemyCharacter> Class)
	{
		ULevelEncounter* Encounter = NewObject<ULevelEncounter>();
		FLevelEncounterEnemy Enemy;
		Enemy.EnemyClass = Class;
		Encounter->Enemies = {Enemy};
		Encounter->MinWaves = Encounter->MaxWaves = 1;
		Encounter->MaxEnemiesPerWave = 1;
		FRichCurve* Curve = Encounter->WaveBudget.GetRichCurve();
		Curve->Reset();
		Curve->AddKey(1.f, 1.f);
		for (const TArray<FLevelArenaStyleEntry>* List : {&Biome.Rooms.SmallArenaStyles, &Biome.Rooms.BigArenaStyles})
		{
			for (const FLevelArenaStyleEntry& Entry : *List)
			{
				const_cast<ULevelArenaStyle*>(Entry.Style.Get())->Encounter = Encounter;
			}
		}
		return Encounter;
	}

	/** Every style of the biome on Set. */
	inline void SetTileSet(const ULevelBiome& Biome, const ULevelTileSet* Set)
	{
		for (ULevelRoomStyle* Style : GetStyles(Biome))
		{
			Style->TileSet = Set;
		}
		EnsureExit(Biome);
		EnsureBossCore(Biome);
	}

	/** Set (with plain tiles added for the base roles it lacks) on every style of the biome: the old biome-wide tile set. */
	inline void UseTileSet(const ULevelBiome& Biome, ULevelTileSet* Set, const TMap<ELevelTileRole, TSoftClassPtr<ALevelTileActor>>& Prefabs = {})
	{
		for (const ELevelTileRole Role : GetBaseRoles())
		{
			if (!Set->FindRole(Role))
			{
				const TSoftClassPtr<ALevelTileActor>* Prefab = Prefabs.Find(Role);
				Set->AddTile(Role, Prefab ? *Prefab : GetPlainPrefab(Role));
			}
		}
		SetTileSet(Biome, Set);
	}

	/** Tiles added to every set the biome's styles use. */
	inline void AddTiles(const ULevelBiome& Biome, const TArray<FTile>& Tiles)
	{
		TArray<ULevelTileSet*> Sets;
		for (const ULevelRoomStyle* Style : GetStyles(Biome))
		{
			if (Style->TileSet)
			{
				Sets.AddUnique(const_cast<ULevelTileSet*>(Style->TileSet.Get()));
			}
		}
		for (ULevelTileSet* Set : Sets)
		{
			for (const FTile& Tile : Tiles)
			{
				Set->AddTile(Tile.Role, Tile.Class, Tile.Weight);
			}
		}
	}
}

#endif
