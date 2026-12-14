// Slums content (SlumsBiome R6): DA_Biome_Slums — the test halls' rooms (arena waves, room styles, puzzles) in the slums
// tiles and style, every room style overridden to the slums materials — and the run's first level in the slums.

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "Run/RunDefinition.h"

namespace SlumsBiomeImpl
{
	const TCHAR* HallsPath = TEXT("/Game/LevelGen/Test/DA_Biome_Test.DA_Biome_Test");
	const TCHAR* RunPath = TEXT("/Game/LevelGen/Run/DA_Run_Default.DA_Run_Default");
	/** How much of a room style's colours show in the slums colours (surfaces, the room light). */
	constexpr float StyleTint = 0.15f;
	constexpr float LightTint = 0.2f;

	void TintColor(bool& bResult, FLinearColor& Result, const bool bStyle, const FLinearColor& Style, const float Weight)
	{
		if (bStyle)
		{
			Result = bResult ? FMath::Lerp(Result, Style, Weight) : Style;
			bResult = true;
		}
	}

	/** Floors by room style: tiles indoors, patterned tiles in the shop, concrete in security arenas, street elsewhere. */
	UMaterialInterface* GetFloor(const ULevelArenaStyle& Style, const SlumsContent::FMaterials& Materials)
	{
		const FString Name = Style.GetName();
		if (Name.Contains(TEXT("Market")))
		{
			return Materials.Pattern;
		}
		if (Name.Contains(TEXT("Office")) || Name.Contains(TEXT("Vault")))
		{
			return Materials.Tiles;
		}
		return Name.Contains(TEXT("Security")) ? Materials.Concrete : Materials.Street;
	}

	/** The style in the slums: slums materials on every role (the style's own grey ones are replaced), the slums tiles. */
	FLevelRoomStyleOverride MakeOverride(const ULevelArenaStyle& Style, const ULevelTileSet& Set, const ULevelTileStyle& SlumsStyle,
		const SlumsContent::FMaterials& Materials)
	{
		FLevelRoomStyleOverride Override;
		Override.Style = &Style;
		Override.Theme = SlumsStyle.Theme;
		Override.Theme.FloorMaterial = GetFloor(Style, Materials);
		// Saturated style colours drown the textures: the slums colours only take a hint of the style's (its lamps keep theirs).
		const FLevelVisualTheme StyleTheme = Style.GetTheme();
		TintColor(Override.Theme.bBaseColor, Override.Theme.BaseColor, StyleTheme.bBaseColor, StyleTheme.BaseColor, StyleTint);
		TintColor(Override.Theme.bAccentColor, Override.Theme.AccentColor, StyleTheme.bAccentColor, StyleTheme.AccentColor, StyleTint);
		TintColor(Override.Theme.bLightTint, Override.Theme.LightTint, StyleTheme.bLightTint, StyleTheme.LightTint, LightTint);
		Override.Theme.bEmissiveColor = false;
		Override.bBlendWeight = true;
		Override.BlendWeight = 1.f;
		Override.TileSet = &Set;
		return Override;
	}

	void OverrideStyles(FLevelRoomsBiome& Rooms, const ULevelTileSet& Set, const ULevelTileStyle& SlumsStyle, const SlumsContent::FMaterials& Materials)
	{
		Rooms.StyleOverrides.Reset();
		for (const TArray<FLevelArenaStyleEntry>* Entries : {&Rooms.BigArenaStyles, &Rooms.SmallArenaStyles, &Rooms.NormalRoomStyles,
			&Rooms.ShopStyles, &Rooms.RewardRoomStyles})
		{
			for (const FLevelArenaStyleEntry& Entry : *Entries)
			{
				const bool bDone = Rooms.StyleOverrides.ContainsByPredicate([&Entry](const FLevelRoomStyleOverride& Override) { return Override.Style == Entry.Style; });
				if (Entry.Style && !bDone)
				{
					Rooms.StyleOverrides.Add(MakeOverride(*Entry.Style, Set, SlumsStyle, Materials));
				}
			}
		}
	}
}

ULevelBiome* SlumsContent::MakeBiome(const ULevelTileSet& Set, const ULevelTileStyle& Style, const FMaterials& Materials)
{
	using namespace SlumsBiomeImpl;
	const ULevelBiome* Halls = LoadObject<ULevelBiome>(nullptr, HallsPath);
	if (!Halls)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no biome %s"), HallsPath);
		return nullptr;
	}
	ULevelBiome* Biome = HudAssetPackages::FindOrCreate<ULevelBiome>(AssetPath(TEXT("DA_Biome_Slums")));
	Biome->DisplayName = INVTEXT("Slums");
	Biome->SignColor = FLinearColor(1.f, 0.45f, 0.15f);
	Biome->LootTable = Halls->LootTable;
	Biome->LootLevel = Halls->LootLevel;
	Biome->ContainerClass = Halls->ContainerClass;
	Biome->Rooms = Halls->Rooms;
	Biome->Rooms.TileSet = &Set;
	Biome->Theme = FLevelVisualTheme();
	Biome->Style = &Style;
	OverrideStyles(Biome->Rooms, Set, Style, Materials);
	HudAssetPackages::Save(*Biome);
	return Biome;
}

bool SlumsContent::PutIntoRun(const ULevelBiome& Biome)
{
	using namespace SlumsBiomeImpl;
	URunDefinition* Run = LoadObject<URunDefinition>(nullptr, RunPath);
	if (!Run || Run->Levels.IsEmpty())
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no run levels in %s"), RunPath);
		return false;
	}
	// The run starts in the slums; later levels may come back to them.
	Run->Levels[0].Biomes = {{&Biome, 1.f}};
	for (int32 Index = 1; Index < Run->Levels.Num(); ++Index)
	{
		TArray<FRunBiomeEntry>& Biomes = Run->Levels[Index].Biomes;
		if (!Biomes.ContainsByPredicate([&Biome](const FRunBiomeEntry& Entry) { return Entry.Biome == &Biome; }))
		{
			Biomes.Add({&Biome, 1.f});
		}
	}
	HudAssetPackages::Save(*Run);
	return true;
}

#endif
