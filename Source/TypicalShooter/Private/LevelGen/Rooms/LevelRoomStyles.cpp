#include "LevelGen/Rooms/LevelRoomStyles.h"

#include "LevelGen/LevelSeeds.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelCoreTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Loot/LootRandom.h"

namespace LevelRoomStylesImpl
{
	/** A weighted pick among the entries with a style; nullptr if none. */
	const ULevelArenaStyle* PickEntry(const TArray<FLevelArenaStyleEntry>& Entries, FRandomStream& Random)
	{
		TArray<float> Weights;
		for (const FLevelArenaStyleEntry& Entry : Entries)
		{
			Weights.Add(Entry.Style ? Entry.Weight : 0.f);
		}
		const int32 Index = LootRandom::PickWeightedIndex(Random, Weights);
		return Index == INDEX_NONE ? nullptr : Entries[Index].Style.Get();
	}

	/** The style with the cores of its tile set (loads their classes). */
	FLevelArenaStyleOption MakeOption(const ULevelRoomStyle& Style, const float Weight)
	{
		FLevelArenaStyleOption Option;
		Option.Height = Style.Height;
		Option.Weight = Weight;
		const FLevelTileSetRole* Role = Style.TileSet ? Style.TileSet->FindRole(ELevelTileRole::Core) : nullptr;
		for (int32 Index = 0; Role && Index < Role->Entries.Num(); ++Index)
		{
			if (const ALevelCoreTileActor* Core = Cast<ALevelCoreTileActor>(Role->Entries[Index].LoadTile()))
			{
				FLevelArenaCoreOption& Added = Option.Cores.AddDefaulted_GetRef();
				Added.Entry = Index;
				Added.Weight = Role->Entries[Index].Weight;
				Added.Cells = Core->Cells;
			}
		}
		return Option;
	}

	/** Roles built from the level's structure; the others (cover, pillars, cores, points, exits) keep their own materials. */
	bool IsStructural(const ELevelTileRole Role)
	{
		switch (Role)
		{
		case ELevelTileRole::Floor:
		case ELevelTileRole::Elevator:
		case ELevelTileRole::Wall:
		case ELevelTileRole::Door:
		case ELevelTileRole::ChamferCorner:
		case ELevelTileRole::ChamferHalf:
			return true;
		default:
			return false;
		}
	}
}

const TArray<FLevelArenaStyleEntry>* LevelRoomStyles::GetArenaEntries(const FLevelBiomeRooms& Rooms, const ELevelRoomKind Kind)
{
	switch (Kind)
	{
	case ELevelRoomKind::BigArena: return &Rooms.BigArenaStyles;
	case ELevelRoomKind::SmallArena: return &Rooms.SmallArenaStyles;
	default: return nullptr;
	}
}

const ULevelRoomStyle* LevelRoomStyles::GetFixedStyle(const FLevelBiomeRooms& Rooms, const ELevelRoomKind Kind)
{
	switch (Kind)
	{
	case ELevelRoomKind::Corridor: return Rooms.CorridorStyle;
	case ELevelRoomKind::Entrance:
	case ELevelRoomKind::MainExit:
	case ELevelRoomKind::BonusElevator:
		return Rooms.ElevatorStyle;
	case ELevelRoomKind::BossArena: return Rooms.BossArenaStyle;
	case ELevelRoomKind::Shop: return Rooms.ShopStyle;
	case ELevelRoomKind::RewardRoom: return Rooms.RewardRoomStyle;
	default: return nullptr;
	}
}

const ULevelTileSet* LevelRoomStyles::GetTileSet(const ULevelRoomStyle* Style)
{
	return Style ? Style->TileSet.Get() : nullptr;
}

TSoftObjectPtr<UMaterialInterface> LevelRoomStyles::GetMaterial(const ULevelTheme* Theme, const ULevelRoomStyle* Style, const ELevelTileRole Role)
{
	if (const FLevelMaterialOverride* Override = Style ? Style->FindMaterialOverride(Role) : nullptr)
	{
		return Override->Material;
	}
	return Theme && LevelRoomStylesImpl::IsStructural(Role) ? Theme->ThemeMaterial : TSoftObjectPtr<UMaterialInterface>();
}

TArray<const ULevelRoomStyle*> LevelRoomStyles::Pick(const FLevelBiomeRooms& Rooms, const FLevelRoomLayout& Layout)
{
	FRandomStream ArenaRandom = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::LevelRoomArenaStyles);
	TArray<const ULevelRoomStyle*> Result;
	for (const FLevelBlock& Block : Layout.Blocks)
	{
		const TArray<FLevelArenaStyleEntry>* Entries = GetArenaEntries(Rooms, Block.Kind);
		// The plan picked the arena's entry already (BiomeSettings R10a, ArenaCores R2).
		if (Entries && Entries->IsValidIndex(Block.StyleEntry))
		{
			Result.Add((*Entries)[Block.StyleEntry].Style.Get());
			continue;
		}
		Result.Add(Entries ? LevelRoomStylesImpl::PickEntry(*Entries, ArenaRandom) : GetFixedStyle(Rooms, Block.Kind));
	}
	return Result;
}

TArray<FLevelArenaStyleOption> LevelRoomStyles::GetArenaOptions(const TArray<FLevelArenaStyleEntry>& Entries)
{
	TArray<FLevelArenaStyleOption> Options;
	for (const FLevelArenaStyleEntry& Entry : Entries)
	{
		Options.Add(Entry.Style ? LevelRoomStylesImpl::MakeOption(*Entry.Style, Entry.Weight) : FLevelArenaStyleOption{ELevelRoomHeight::OneLayer, 0.f});
	}
	return Options;
}

void LevelRoomStyles::FillPlanParams(const FLevelBiomeRooms& Rooms, FLevelRoomsParams& Params)
{
	Params.BigArenaStyles = GetArenaOptions(Rooms.BigArenaStyles);
	Params.SmallArenaStyles = GetArenaOptions(Rooms.SmallArenaStyles);
	if (const ULevelBossArenaStyle* Boss = Rooms.BossArenaStyle)
	{
		Params.BossArenaSize = Boss->Size;
		Params.BossArenaHeight = Boss->Height;
		Params.BossArenaStyle = LevelRoomStylesImpl::MakeOption(*Boss, 1.f);
	}
	if (const ULevelCorridorStyle* Corridors = Rooms.CorridorStyle)
	{
		Params.CorridorStraightChance = Corridors->StraightChance;
	}
}

FLevelRoomsParams LevelRoomStyles::GetPlanParams(const FLevelBiomeRooms& Rooms, const FLevelRoomsParams& Params)
{
	FLevelRoomsParams Filled = Params;
	FillPlanParams(Rooms, Filled);
	return Filled;
}

TArray<const ULevelTileSet*> LevelRoomStyles::GetAllTileSets(const FLevelBiomeRooms& Rooms)
{
	TArray<const ULevelRoomStyle*> Styles = {Rooms.CorridorStyle, Rooms.ElevatorStyle, Rooms.ShopStyle, Rooms.RewardRoomStyle, Rooms.BossArenaStyle};
	for (const TArray<FLevelArenaStyleEntry>* List : {&Rooms.SmallArenaStyles, &Rooms.BigArenaStyles})
	{
		for (const FLevelArenaStyleEntry& Entry : *List)
		{
			Styles.Add(Entry.Style);
		}
	}
	TArray<const ULevelTileSet*> Sets;
	for (const ULevelRoomStyle* Style : Styles)
	{
		if (const ULevelTileSet* Set = GetTileSet(Style))
		{
			Sets.AddUnique(Set);
		}
	}
	return Sets;
}
