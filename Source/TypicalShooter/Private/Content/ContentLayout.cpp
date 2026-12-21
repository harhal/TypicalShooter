#include "Content/ContentLayout.h"

#include "Run/RunBiomeCatalogue.h"

namespace ContentLayoutImpl
{
	struct FPrefixType
	{
		const TCHAR* Prefix;
		const TCHAR* Type;
	};

	/** Longest prefixes first: DA_TileSet_ before DA_Tile_. */
	const FPrefixType LevelsTypes[] = {
		{TEXT("DA_TileSet_"), TEXT("TileSets")},
		{TEXT("DA_Tile_"), TEXT("Tiles")},
		{TEXT("DA_Core_"), TEXT("Tiles")},
		{TEXT("DA_Structure_"), TEXT("Tiles")},
		{TEXT("DA_Slot_"), TEXT("SlotObjects")},
		{TEXT("DA_Encounter_"), TEXT("Encounters")},
		{TEXT("DA_Biome_"), TEXT("Biomes")},
		{TEXT("DA_Theme_"), TEXT("Biomes")},
		{TEXT("DA_Run_"), TEXT("Runs")},
		{TEXT("DA_Layout_"), TEXT("Runs")},
		{TEXT("BP_"), TEXT("Prefabs")},
		{TEXT("MI_"), TEXT("Materials")},
		{TEXT("MF_"), TEXT("Materials")},
		{TEXT("M_"), TEXT("Materials")},
		{TEXT("Lvl_"), TEXT("Maps")},
	};

	/** DA_ArenaStyle_X, DA_CorridorStyle_X, DA_ShopStyle_X…: a style asset. */
	bool IsStyleName(const FString& Name)
	{
		const int32 Style = Name.Find(TEXT("Style_"));
		return Name.StartsWith(TEXT("DA_")) && Style > 3 && !Name.StartsWith(TEXT("DA_TileSet_"));
	}
}

FString ContentLayout::GetTierFolder(const int32 Tier)
{
	return Tier == RunBiomeCatalogue::FinaleTier ? FString(TEXT("Finale")) : FString::Printf(TEXT("Tier%d"), Tier);
}

FString ContentLayout::GetLevelsType(const FString& AssetName)
{
	using namespace ContentLayoutImpl;
	if (IsStyleName(AssetName))
	{
		return TEXT("Styles");
	}
	for (const FPrefixType& Entry : LevelsTypes)
	{
		if (AssetName.StartsWith(Entry.Prefix, ESearchCase::CaseSensitive))
		{
			return Entry.Type;
		}
	}
	return FString();
}

FString ContentLayout::GetFolder(const TCHAR* Domain, const FString& Type, const FScope& Scope)
{
	return FString::Printf(TEXT("/Game/%s/%s/%s/%s/%s"), Domain, *Type, *Scope.Tier, *Scope.Biome, *Scope.Room);
}

FString ContentLayout::GetSharedFolder(const TCHAR* Domain, const FString& Type)
{
	return GetFolder(Domain, Type, FScope());
}

FString ContentLayout::GetSharedPath(const TCHAR* Domain, const FString& Type, const FString& AssetName)
{
	return GetSharedFolder(Domain, Type) / AssetName;
}

FString ContentLayout::GetLevelsPath(const FScope& Scope, const FString& AssetName)
{
	return GetFolder(Levels, GetLevelsType(AssetName), Scope) / AssetName;
}

ContentLayout::FScope ContentLayout::GetGreyScope(const FString& AssetName)
{
	FScope Scope;
	if (AssetName == TEXT("DA_Biome_Test") || AssetName == TEXT("DA_Theme_TestHalls"))
	{
		Scope.Biome = TEXT("Test");
		return Scope;
	}
	static const TCHAR* Kinds[] = {TEXT("Arena"), TEXT("Corridor"), TEXT("Shop"), TEXT("RewardRoom"), TEXT("Elevator")};
	FString Rest = AssetName;
	if (!Rest.RemoveFromStart(TEXT("DA_TileSet_")) && !(GetLevelsType(AssetName) == TEXT("Styles") && Rest.RemoveFromStart(TEXT("DA_"))))
	{
		return Scope;
	}
	for (const TCHAR* Kind : Kinds)
	{
		FString Name = Rest;
		if (Name.RemoveFromStart(FString(Kind) + TEXT("Style_")) || Name.RemoveFromStart(FString(Kind) + TEXT("_")))
		{
			Scope.Room = FString(Kind) + TEXT("_") + Name;
			return Scope;
		}
	}
	return Scope;
}

FString ContentLayout::GetGreyPath(const FString& AssetName)
{
	return GetLevelsPath(GetGreyScope(AssetName), AssetName);
}

FString ContentLayout::ToObjectPath(const FString& PackagePath)
{
	return PackagePath + TEXT(".") + FPackageName::GetShortName(PackagePath);
}
