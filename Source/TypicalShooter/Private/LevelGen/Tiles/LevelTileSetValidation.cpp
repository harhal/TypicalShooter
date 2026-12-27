// Checks of tile sets and styles, data validation reports (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileValidation.h"

#include "Content/ProblemText.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelTier.h"
#include "LevelGen/LevelThemeSettings.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelBossArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelCoreValidation.h"

#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/TileStateNeeds.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileComponents.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelGen/LevelTheme.h"
#include "Misc/DataValidation.h"

namespace LevelTileSetValidationPrivate
{
	/** The roles every room is built of; what only arenas need is checked per style (CheckStyle). */
	const ELevelTileRole RequiredRoles[] = {ELevelTileRole::Floor, ELevelTileRole::Elevator, ELevelTileRole::Wall, ELevelTileRole::Door,
		ELevelTileRole::ChamferCorner, ELevelTileRole::ChamferHalf};

	FString GetRoleName(const ELevelTileRole Role)
	{
		return StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role));
	}

	bool HasGeneralTile(const ULevelTileSet& Set, const ELevelTileRole Role)
	{
		const FLevelTileSetRole* Group = Set.FindRole(Role);
		return Group && Group->Entries.ContainsByPredicate([](const FLevelTileSetEntry& Entry) { return Entry.IsUsable(); });
	}

	/** A need of Role's places no tile of Set meets is an error (TileStates R13); a set without any tile of it is reported elsewhere. */
	void CheckTileStates(const FString& Where, const ULevelTileSet& Set, const ELevelTileRole Role, TArray<FLevelTileIssue>& Issues)
	{
		if (!HasGeneralTile(Set, Role))
		{
			return;
		}
		for (const int32 States : TileStateNeeds::GetAll(Role))
		{
			FLevelTileQuery Query;
			Query.Role = Role;
			Query.States = States;
			if (LevelTiles::Pick(Set, Query, 0).IsNull())
			{
				Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: no %s tile in %s supports the states %s; its places stay empty."),
					*Where, *GetRoleName(Role), *Set.GetName(), *TileStateNeeds::Describe(States))});
			}
		}
	}

	/** An arena's reward may be opened by a puzzle: without power lamps at the reward its progress is not seen (TileStates R38e). */
	void CheckRewardLamps(const ULevelArenaStyle& Style, TArray<FLevelTileIssue>& Issues)
	{
		for (const ELevelTileRole Role : {ELevelTileRole::RewardPoint, ELevelTileRole::Core})
		{
			const FLevelTileSetRole* Group = Style.TileSet->FindRole(Role);
			for (const FLevelTileSetEntry& Entry : Group ? Group->Entries : TArray<FLevelTileSetEntry>())
			{
				const UClass* Prefab = Entry.TileClass.LoadSynchronous();
				if (Prefab && !LevelTilePoints::Collect(Prefab).Rewards.IsEmpty() && LevelTileComponents::CollectTransforms<ULevelPowerLampsComponent>(Prefab).IsEmpty())
				{
					Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%s: %s has a reward point but no power lamps; the progress of its puzzle is not shown."),
						*Style.GetName(), *Prefab->GetName())});
				}
			}
		}
	}

	/** Entries of Group: their count without a tile goes to Empty; no weight, no such class, a tile of another role (TileActor R4). */
	void CheckEntries(const FLevelTileSetRole& Group, int32& Empty, TArray<FLevelTileIssue>& Issues)
	{
		for (const FLevelTileSetEntry& Entry : Group.Entries)
		{
			if (Entry.TileClass.IsNull())
			{
				++Empty;
				continue;
			}
			const FString Name = Entry.TileClass.GetAssetName();
			if (Entry.Weight <= 0.f)
			{
				Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%s has weight 0 and is never picked."), *Name)});
			}
			const ALevelTileActor* Tile = Entry.LoadTile();
			if (!Tile)
			{
				Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s does not load."), *Entry.TileClass.ToString())});
			}
			else if (Tile->TileRole != Group.Role)
			{
				Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s is a %s tile, it does not belong in the group of %s."),
					*Name, *GetRoleName(Tile->TileRole), *GetRoleName(Group.Role))});
			}
		}
	}

	/** Reward rooms hang off arenas and corridors: both host puzzles and mechanisms; offers stand in shops only. */
	void CheckSlotObjects(const ULevelRoomStyle& Style, TArray<FLevelTileIssue>& Issues)
	{
		// Puzzles and mechanisms stand in corridors and arenas, never on a boss arena (BossArena R2).
		const bool bHasPuzzles = Style.IsA<ULevelCorridorStyle>() || (Style.IsA<ULevelArenaStyle>() && !Style.IsA<ULevelBossArenaStyle>());
		for (const ELevelSlotKind Kind : TEnumRange<ELevelSlotKind>())
		{
			const bool bUsed = Kind == ELevelSlotKind::ShopOffer ? Style.IsA<ULevelShopStyle>() : bHasPuzzles;
			const int32 States = TileStateNeeds::ForSlotObject(Kind);
			if (bUsed && LevelSlotObjects::HasObject(*Style.TileSet, Kind) && !LevelSlotObjects::HasObject(*Style.TileSet, Kind, States))
			{
				Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: no %s slot object in %s supports the states %s; its slots stay empty."),
					*Style.GetName(), *LevelSlotObjects::GetKindName(Kind), *Style.TileSet->GetName(), *TileStateNeeds::Describe(States))});
			}
			if (bUsed && !LevelSlotObjects::HasObject(*Style.TileSet, Kind))
			{
				Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: no usable %s slot object in %s; its slots stay empty."),
					*Style.GetName(), *LevelSlotObjects::GetKindName(Kind), *Style.TileSet->GetName())});
			}
		}
	}

	/** The biome has a boss arena and its tier a boss to fight there (BossArena R6). */
	void CheckBoss(const ULevelBiome& Biome, TArray<FLevelTileIssue>& Issues)
	{
		if (!Biome.Rooms.BossArenaStyle)
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("No boss arena style: the boss arena has no tiles."))});
		}
		if (!Biome.Tier)
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("No tier: the boss arena has no boss."))});
		}
		else if (Biome.Tier->BossClass.IsNull())
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The tier %s has no boss."), *Biome.Tier->GetName())});
		}
	}

	/** Every shop tile has a slot for each of the goods (TileActor R14). */
	void CheckShopTiles(const ULevelShopStyle& Shop, TArray<FLevelTileIssue>& Issues)
	{
		const FLevelTileSetRole* Group = Shop.TileSet->FindRole(ELevelTileRole::Shop);
		for (const FLevelTileSetEntry& Entry : Group ? Group->Entries : TArray<FLevelTileSetEntry>())
		{
			const UClass* Tile = Entry.TileClass.LoadSynchronous();
			const int32 Slots = Tile ? LevelSlots::Collect(Tile).FilterByPredicate([](const FLevelTileSlot& Slot) { return Slot.Accepts(ELevelSlotKind::ShopOffer); }).Num() : 0;
			if (Tile && Slots < Shop.GetOfferCount())
			{
				Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: %s has %d ShopOffer slots for %d goods; the rest is not sold."),
					*Shop.GetName(), *Tile->GetName(), Slots, Shop.GetOfferCount())});
			}
		}
	}

	/** Colour parameters the theme sets. */
	TArray<FName> GetSetColors(const FLevelThemeColors& Theme)
	{
		TArray<FName> Names;
		if (Theme.bBaseColor) { Names.Add(ULevelThemeSettings::Get().BaseParameter); }
		if (Theme.bAccentColor) { Names.Add(ULevelThemeSettings::Get().AccentParameter); }
		if (Theme.bEmissiveColor) { Names.Add(ULevelThemeSettings::Get().EmissiveParameter); }
		return Names;
	}
}

TArray<FLevelTileIssue> LevelTileValidation::CheckSet(const ULevelTileSet& Set)
{
	using namespace LevelTileSetValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	int32 Empty = 0;
	for (const FLevelTileSetRole& Role : Set.Roles)
	{
		CheckEntries(Role, Empty, Issues);
	}
	for (const FLevelSlotObjectEntry& Entry : Set.SlotObjects)
	{
		Empty += Entry.Object ? 0 : 1;
		if (Entry.Object && Entry.Weight <= 0.f)
		{
			Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%s has weight 0 and is never picked."), *Entry.Object->GetName())});
		}
	}
	if (Empty > 0)
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%d empty entries in role groups."), Empty)});
	}
	TArray<FString> Missing;
	for (const ELevelTileRole Role : RequiredRoles)
	{
		if (!HasGeneralTile(Set, Role))
		{
			Missing.Add(GetRoleName(Role));
		}
	}
	if (!Missing.IsEmpty())
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(
			TEXT("No usable tile for %s: such pieces are left out of rooms of this set."), *FString::Join(Missing, TEXT(", ")))});
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelTileValidation::CheckStyle(const ULevelRoomStyle& Style)
{
	using namespace LevelTileSetValidationPrivate;
	if (!Style.TileSet)
	{
		return {{ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s has no tile set: its rooms cannot be built."), *Style.GetName())}};
	}
	TArray<ELevelTileRole> Roles = {ELevelTileRole::Floor, ELevelTileRole::Wall, ELevelTileRole::Door, ELevelTileRole::ChamferCorner,
		ELevelTileRole::ChamferHalf, ELevelTileRole::Elevator};
	if (Style.IsA<ULevelElevatorStyle>())
	{
		Roles.Add(ELevelTileRole::ElevatorCab);
	}
	TArray<FLevelTileIssue> Issues;
	CheckSlotObjects(Style, Issues);
	if (const ULevelShopStyle* Shop = Cast<ULevelShopStyle>(&Style))
	{
		Roles.Add(ELevelTileRole::Shop);
		CheckShopTiles(*Shop, Issues);
	}
	if (Style.IsA<ULevelCorridorStyle>() || Style.IsA<ULevelArenaStyle>())
	{
		// Only their doors are sealed, powered or broken.
		CheckTileStates(Style.GetName(), *Style.TileSet, ELevelTileRole::Door, Issues);
	}
	if (!Style.IsA<ULevelCorridorStyle>() && !Style.IsA<ULevelElevatorStyle>() && !Style.IsA<ULevelShopStyle>())
	{
		// Arenas and reward rooms: rewards are given out at reward points (R17); a bonus elevator's by its exit.
		Roles.Add(ELevelTileRole::RewardPoint);
	}
	if (const ULevelArenaStyle* Arena = Cast<ULevelArenaStyle>(&Style))
	{
		CheckRewardLamps(*Arena, Issues);
		// Only arenas fight, and every arena does: enemies come from the spawn tiles (BiomeSettings R6a, R6b).
		Roles.Append({ELevelTileRole::Cover, ELevelTileRole::Pillar, ELevelTileRole::SpawnPoint});
		const ULevelBossArenaStyle* BossArena = Cast<ULevelBossArenaStyle>(Arena);
		if (BossArena && BossArena->Size.Min < 1)
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s has no size: the boss arena gets the smallest one."), *Style.GetName())});
		}
		if (!BossArena && !Arena->Encounter)
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s has no encounter: its arenas have no enemies."), *Style.GetName())});
		}
	}
	else if (HasGeneralTile(*Style.TileSet, ELevelTileRole::SpawnPoint))
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%s: the %s tiles of %s are never placed, only arenas fight."),
			*Style.GetName(), *GetRoleName(ELevelTileRole::SpawnPoint), *Style.TileSet->GetName())});
	}
	for (const ELevelTileRole Role : Roles)
	{
		if (!HasGeneralTile(*Style.TileSet, Role))
		{
			Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("%s: no usable %s tile in %s; such pieces are left out of its rooms."),
				*Style.GetName(), *GetRoleName(Role), *Style.TileSet->GetName())});
		}
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelTileValidation::CheckTheme(const ULevelTheme& Theme)
{
	using namespace LevelTileSetValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	const UMaterialInterface* Material = Theme.ThemeMaterial.LoadSynchronous();
	if (!Material)
	{
		return Issues;
	}
	for (const FName Color : GetSetColors(Theme.Colors))
	{
		FLinearColor Value;
		if (!Material->GetVectorParameterValue(FHashedMaterialParameterInfo(Color), Value))
		{
			Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("Material %s has no vector parameter %s: the theme's colour does not reach it."),
				*Material->GetName(), *Color.ToString())});
		}
	}
	return Issues;
}

#if WITH_EDITOR
EDataValidationResult LevelTileValidation::Report(const TArray<FLevelTileIssue>& Issues, FDataValidationContext& Context)
{
	EDataValidationResult Result = EDataValidationResult::Valid;
	for (const FLevelTileIssue& Issue : Issues)
	{
		if (Issue.Severity == ELevelTileIssueSeverity::Error)
		{
			Context.AddError(FText::FromString(Issue.Message));
			Result = EDataValidationResult::Invalid;
		}
		else
		{
			Context.AddWarning(FText::FromString(Issue.Message));
		}
	}
	return Result;
}
#endif

#if WITH_EDITOR
EDataValidationResult ULevelTileSet::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(LevelTileValidation::CheckSet(*this), Context));
}

EDataValidationResult ULevelRoomStyle::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(LevelTileValidation::CheckStyle(*this), Context));
}

EDataValidationResult ULevelBiome::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(LevelTileValidation::CheckBiome(*this), Context));
}

EDataValidationResult ULevelTheme::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(LevelTileValidation::CheckTheme(*this), Context));
}
#endif

TArray<FLevelTileIssue> LevelTileValidation::CheckBiome(const ULevelBiome& Biome)
{
	TArray<FLevelTileIssue> Issues;
	const ULevelRoomStyle* RewardRoom = Biome.Rooms.RewardRoomStyle.Get();
	if (RewardRoom && RewardRoom->TileSet)
	{
		Issues.Append(LevelCoreValidation::CheckRewardCores(*RewardRoom->TileSet));
	}
	// Exits are tiles of the elevator style only (BiomeSettings T5), and the only way out of a level.
	const ULevelRoomStyle* Elevator = Biome.Rooms.ElevatorStyle.Get();
	const FLevelTileSetRole* ElevatorExits = Elevator && Elevator->TileSet ? Elevator->TileSet->FindRole(ELevelTileRole::Exit) : nullptr;
	if (!ElevatorExits || ElevatorExits->Entries.IsEmpty())
	{
		Issues.Add({ELevelTileIssueSeverity::Error, PROBLEM_TEXT(TEXT("The elevator style's tile set has no Exit tile: the level has no exits."))});
	}
	else
	{
		LevelTileSetValidationPrivate::CheckTileStates(Elevator->GetName(), *Elevator->TileSet, ELevelTileRole::Exit, Issues);
	}
	LevelTileSetValidationPrivate::CheckBoss(Biome, Issues);
	TArray<const ULevelRoomStyle*> Others = {Biome.Rooms.CorridorStyle.Get(), Biome.Rooms.ShopStyle.Get(), Biome.Rooms.RewardRoomStyle.Get(),
		Biome.Rooms.BossArenaStyle.Get()};
	for (const TArray<FLevelArenaStyleEntry>* List : {&Biome.Rooms.BigArenaStyles, &Biome.Rooms.SmallArenaStyles})
	{
		for (const FLevelArenaStyleEntry& Entry : *List)
		{
			Others.AddUnique(Entry.Style);
		}
	}
	for (const ULevelRoomStyle* Style : Others)
	{
		const FLevelTileSetRole* Exits = Style && Style->TileSet ? Style->TileSet->FindRole(ELevelTileRole::Exit) : nullptr;
		if (Exits && !Exits->Entries.IsEmpty())
		{
			Issues.Add({ELevelTileIssueSeverity::Warning, PROBLEM_TEXT(TEXT("%s: Exit tiles belong to the elevator style only; they are never used here."), *Style->GetName())});
		}
	}
	return Issues;
}
