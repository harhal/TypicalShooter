// The biome folders of the run (RunBiomes R3, R4): DA_Biome_<Name> with the catalogue's styles, its theme and surface
// material. Made once; what exists is left as it is.

#include "Run/BiomeContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "Loot/LootTable.h"
#include "Materials/MaterialInstanceConstant.h"
#include "UI/Style/ItemIcons.h"

namespace BiomeContentBiomesImpl
{
	using namespace RunBiomeCatalogue;

	const TCHAR* ThemeMaterialPath = TEXT("/Game/Levels/Materials/Common/Common/Common/M_LevelTheme.M_LevelTheme");
	const TCHAR* LootTablePath = TEXT("/Game/Items/LootTables/Common/Common/Common/DA_LootTable_TestCrate.DA_LootTable_TestCrate");

	template <typename T>
	const T* LoadStyle(const FStyle* Style)
	{
		if (!Style)
		{
			return nullptr;
		}
		const FString Path = BiomeContent::GetStylePath(*Style);
		return LoadObject<T>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
	}

	TArray<FLevelArenaStyleEntry> MakeArenas(const TArray<TPair<const FStyle*, float>>& Arenas)
	{
		TArray<FLevelArenaStyleEntry> Result;
		for (const TPair<const FStyle*, float>& Arena : Arenas)
		{
			FLevelArenaStyleEntry& Entry = Result.AddDefaulted_GetRef();
			Entry.Style = LoadStyle<ULevelArenaStyle>(Arena.Key);
			Entry.Weight = Arena.Value;
		}
		return Result;
	}

	FLevelBiomeRooms MakeRooms(const FBiome& Biome)
	{
		const FBiomeStyles Styles = GetBiomeStyles(Biome);
		FLevelBiomeRooms Rooms;
		Rooms.CorridorStyle = LoadStyle<ULevelCorridorStyle>(Styles.Corridor);
		Rooms.ElevatorStyle = LoadStyle<ULevelElevatorStyle>(Styles.Elevator);
		Rooms.ShopStyle = LoadStyle<ULevelShopStyle>(Styles.Shop);
		Rooms.RewardRoomStyle = LoadStyle<ULevelRoomStyle>(Styles.RewardRoom);
		Rooms.BigArenaStyles = MakeArenas(Styles.BigArenas);
		Rooms.SmallArenaStyles = MakeArenas(Styles.SmallArenas);
		return Rooms;
	}

	/** Materials/MI_<Name>_Surface: an instance of the theme's master material, the place for the biome's textures. */
	UMaterialInterface* MakeSurface(const FBiome& Biome)
	{
		bool bCreated = false;
		const FString Path = BiomeContent::GetBiomeAssetPath(Biome, TEXT("MI_") + Biome.Name + TEXT("_Surface"));
		UMaterialInstanceConstant* Surface = BiomeContent::LoadOrCreate<UMaterialInstanceConstant>(Path, bCreated);
		if (Surface && bCreated)
		{
			Surface->PreEditChange(nullptr);
			Surface->SetParentEditorOnly(LoadObject<UMaterialInterface>(nullptr, ThemeMaterialPath));
			Surface->PostEditChange();
			HudAssetPackages::Save(*Surface);
		}
		return Surface;
	}

	const ULevelTheme* MakeTheme(const FBiome& Biome)
	{
		bool bCreated = false;
		ULevelTheme* Theme = BiomeContent::LoadOrCreate<ULevelTheme>(BiomeContent::GetBiomeAssetPath(Biome, TEXT("DA_Theme_") + Biome.Name), bCreated);
		if (Theme && bCreated)
		{
			Theme->ThemeMaterial = MakeSurface(Biome);
			Theme->Colors.bBaseColor = Theme->Colors.bAccentColor = Theme->Colors.bEmissiveColor = true;
			Theme->Colors.BaseColor = Biome.BaseColor;
			Theme->Colors.AccentColor = Biome.AccentColor;
			Theme->Colors.EmissiveColor = FLinearColor::Black;
			Theme->bLightTint = true;
			Theme->LightTint = Biome.LightTint;
			HudAssetPackages::Save(*Theme);
		}
		return Theme;
	}

	bool MakeBiome(const FBiome& Biome)
	{
		bool bCreated = false;
		ULevelBiome* Asset = BiomeContent::LoadOrCreate<ULevelBiome>(BiomeContent::GetBiomePath(Biome), bCreated);
		if (Asset && bCreated)
		{
			Asset->DisplayName = FText::FromString(Biome.DisplayName);
			Asset->Icon = ItemIcons::Find(*Biome.Icon); // placeholder pixel icons until biome icons are drawn
			Asset->LootTable = LoadObject<ULootTable>(nullptr, LootTablePath);
			Asset->Theme = MakeTheme(Biome);
			Asset->Rooms = MakeRooms(Biome);
			HudAssetPackages::Save(*Asset);
		}
		return Asset != nullptr;
	}
}

ContentLayout::FScope BiomeContent::GetBiomeScope(const RunBiomeCatalogue::FBiome& Biome)
{
	ContentLayout::FScope Scope;
	Scope.Tier = ContentLayout::GetTierFolder(Biome.Tier);
	Scope.Biome = Biome.Name;
	return Scope;
}

FString BiomeContent::GetBiomeAssetPath(const RunBiomeCatalogue::FBiome& Biome, const FString& AssetName)
{
	return ContentLayout::GetLevelsPath(GetBiomeScope(Biome), AssetName);
}

FString BiomeContent::GetBiomePath(const RunBiomeCatalogue::FBiome& Biome)
{
	return GetBiomeAssetPath(Biome, TEXT("DA_Biome_") + Biome.Name);
}

bool BiomeContent::MakeBiomes()
{
	int32 Failed = 0;
	for (const RunBiomeCatalogue::FBiome& Biome : RunBiomeCatalogue::GetBiomes())
	{
		Failed += BiomeContentBiomesImpl::MakeBiome(Biome) ? 0 : 1;
	}
	Failed += BiomeContentBiomesImpl::MakeBiome(RunBiomeCatalogue::GetFinale()) ? 0 : 1;
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyBiomesContent: %d biomes and the finale, %d failed"), RunBiomeCatalogue::GetBiomes().Num(), Failed);
	return Failed == 0;
}

#endif
