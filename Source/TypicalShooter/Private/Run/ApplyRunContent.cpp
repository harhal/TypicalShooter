// Grey box content of the run (Run R18), run by -run=ApplyLevelGenContent after the layered level content: the theme
// material (M_LevelTheme: base / accent / emissive parameters), biome themes, a second biome, three arena styles with
// grey box decor and DA_Run_Default (6 levels at 1, 10, 20, 30, 40, 50).

#include "LevelGen/LevelGenContentUtils.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyTypesContent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyProp.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"

namespace RunContentImpl
{
	const TCHAR* EnemyClass = TEXT("/Game/Enemies/Blueprints/BP_Enemy.BP_Enemy_C");
	/** Scalar parameters of M_LevelTheme: 0 = base colour, 1 = accent colour; brightness of the colour. */
	const FName AccentShare(TEXT("Theme.AccentShare"));
	const FName Shade(TEXT("Theme.Shade"));
	/** Floors darker than walls, for contrast (art direction). */
	constexpr float FloorShade = 0.45f;
	/** Levels of the run's six levels (decision: linear, step 10). */
	const TArray<int32> RunLevels = {1, 10, 20, 30, 40, 50};

	FString AssetPath(const TCHAR* Name)
	{
		return FString::Printf(TEXT("%s/Run/%s"), LevelGenContent::Root, Name);
	}

	template <typename T>
	T* AddExpression(UMaterial& Material)
	{
		T* Expression = NewObject<T>(&Material);
		Expression->Material = &Material;
		Material.GetExpressionCollection().AddExpression(Expression);
		return Expression;
	}

	UMaterialExpressionVectorParameter* AddColor(UMaterial& Material, const FName Name, const FLinearColor& Default)
	{
		UMaterialExpressionVectorParameter* Parameter = AddExpression<UMaterialExpressionVectorParameter>(Material);
		Parameter->ParameterName = Name;
		Parameter->DefaultValue = Default;
		return Parameter;
	}

	UMaterialExpressionScalarParameter* AddScalar(UMaterial& Material, const FName Name, const float Default)
	{
		UMaterialExpressionScalarParameter* Parameter = AddExpression<UMaterialExpressionScalarParameter>(Material);
		Parameter->ParameterName = Name;
		Parameter->DefaultValue = Default;
		return Parameter;
	}

	/** Base colour = lerp(Theme.Base, Theme.Accent, Theme.AccentShare) x Theme.Shade, emissive = Theme.Emissive. */
	UMaterial* MakeThemeMaterial()
	{
		UMaterial* Material = HudAssetPackages::FindOrCreate<UMaterial>(AssetPath(TEXT("M_LevelTheme")));
		Material->PreEditChange(nullptr);
		Material->GetExpressionCollection().Empty();
		UMaterialExpressionLinearInterpolate* Lerp = AddExpression<UMaterialExpressionLinearInterpolate>(*Material);
		Lerp->A.Connect(0, AddColor(*Material, FLevelVisualTheme::BaseParameter, FLinearColor::Gray));
		Lerp->B.Connect(0, AddColor(*Material, FLevelVisualTheme::AccentParameter, FLinearColor::White));
		Lerp->Alpha.Connect(0, AddScalar(*Material, AccentShare, 0.f));
		UMaterialExpressionMultiply* Shaded = AddExpression<UMaterialExpressionMultiply>(*Material);
		Shaded->A.Connect(0, Lerp);
		Shaded->B.Connect(0, AddScalar(*Material, Shade, 1.f));
		UMaterialEditorOnlyData* Data = Material->GetEditorOnlyData();
		Data->BaseColor.Connect(0, Shaded);
		Data->EmissiveColor.Connect(0, AddColor(*Material, FLevelVisualTheme::EmissiveParameter, FLinearColor::Black));
		Material->bUsedWithSkeletalMesh = true; // enemy bodies (UEnemyLookComponent::bTintBodyMesh)
		Material->PostEditChange();
		HudAssetPackages::Save(*Material);
		return Material;
	}

	/** M_LevelTheme with a scalar parameter set: MI_LevelTheme_Accent (accent colour: doorways, ramps, decor),
	 *  MI_LevelTheme_Floor (darker). */
	UMaterialInterface* MakeInstance(UMaterial& Parent, const TCHAR* Name, const FName Parameter, const float Value)
	{
		UMaterialInstanceConstant* Instance = HudAssetPackages::FindOrCreate<UMaterialInstanceConstant>(AssetPath(Name));
		Instance->PreEditChange(nullptr);
		Instance->SetParentEditorOnly(&Parent);
		Instance->ClearParameterValuesEditorOnly();
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(Parameter), Value);
		Instance->PostEditChange();
		HudAssetPackages::Save(*Instance);
		return Instance;
	}

	/** M_LevelTheme glowing: lit lamps, counted puzzle triggers (gold = interactive, art direction). */
	UMaterialInterface* MakeLitInstance(UMaterial& Parent)
	{
		UMaterialInstanceConstant* Instance = HudAssetPackages::FindOrCreate<UMaterialInstanceConstant>(AssetPath(TEXT("MI_LevelTheme_Lit")));
		Instance->PreEditChange(nullptr);
		Instance->SetParentEditorOnly(&Parent);
		Instance->ClearParameterValuesEditorOnly();
		Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(AccentShare), 1.f);
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FLevelVisualTheme::AccentParameter), FLinearColor(1.f, 0.75f, 0.2f));
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FLevelVisualTheme::EmissiveParameter), FLinearColor(4.f, 2.6f, 0.6f));
		Instance->PostEditChange();
		HudAssetPackages::Save(*Instance);
		return Instance;
	}

	struct FMaterials
	{
		UMaterialInterface* Surface = nullptr;
		UMaterialInterface* Floor = nullptr;
		UMaterialInterface* Accent = nullptr;
	};

	FLevelVisualTheme MakeBiomeTheme(const FMaterials& Materials, const FLinearColor& Base, const FLinearColor& Accent, const FLinearColor& Light)
	{
		FLevelVisualTheme Theme;
		Theme.FloorMaterial = Materials.Floor;
		Theme.WallMaterial = Materials.Surface;
		Theme.DoorwayMaterial = Materials.Accent;
		Theme.RampMaterial = Materials.Accent;
		Theme.StripeMaterial = Materials.Accent;
		Theme.bBaseColor = Theme.bAccentColor = Theme.bEmissiveColor = Theme.bLightTint = true;
		Theme.BaseColor = Base;
		Theme.AccentColor = Accent;
		Theme.EmissiveColor = FLinearColor::Black;
		Theme.LightTint = Light;
		return Theme;
	}

	/** A decor tile of a grey prop (PuzzleSlots R4): DA_Tile_Decor_<Name without BP_GreyDecor_>. */
	const ULevelTile* MakeDecor(const TCHAR* Name, const FVector& Size, UMaterialInterface* Material, const float Weight)
	{
		FString TileName = Name;
		TileName.RemoveFromStart(TEXT("BP_GreyDecor_"));
		ULevelTile* Tile = HudAssetPackages::FindOrCreate<ULevelTile>(FString::Printf(TEXT("%s/Tiles/DA_Tile_Decor_%s"), LevelGenContent::Root, *TileName));
		Tile->Role = ELevelTileRole::Decor;
		Tile->Prefab = TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<ALevelGreyProp>(Name, [&Size, Material](ALevelGreyProp& Prop)
		{
			Prop.Size = Size;
			Prop.Material = Material;
		}));
		Tile->Weight = Weight;
		Tile->RoomKinds.Reset();
		Tile->Layers = 0;
		HudAssetPackages::Save(*Tile);
		return Tile;
	}

	/** The style's own tile set: DA_TileSet_<style name without DA_ArenaStyle_> (PuzzleSlots R5). */
	void SetTiles(ULevelArenaStyle& Style, const TArray<const ULevelTile*>& Tiles)
	{
		FString Name = Style.GetName();
		Name.RemoveFromStart(TEXT("DA_ArenaStyle_"));
		ULevelTileSet* Set = HudAssetPackages::FindOrCreate<ULevelTileSet>(FString::Printf(TEXT("%s/Tiles/DA_TileSet_Arena%s"), LevelGenContent::Root, *Name));
		Set->Tiles.Reset();
		for (const ULevelTile* Tile : Tiles)
		{
			Set->Tiles.Add(Tile);
		}
		HudAssetPackages::Save(*Set);
		Style.TileSet = Set;
	}

	FLevelEncounterEnemy MakeEnemy(UClass* Class, const float Weight, const float Cost, const int32 MinLevel)
	{
		FLevelEncounterEnemy Enemy;
		Enemy.EnemyClass = Class;
		Enemy.Weight = Weight;
		Enemy.Cost = Cost;
		Enemy.MinLevel = MinLevel;
		return Enemy;
	}

	/** The style's look: base / accent / emissive shifted towards these, its own arena light. */
	ULevelArenaStyle* MakeStyle(const TCHAR* Name, const FLinearColor& Base, const FLinearColor& Accent, const FLinearColor& Emissive,
		const FLinearColor& Light)
	{
		ULevelArenaStyle* Style = HudAssetPackages::FindOrCreate<ULevelArenaStyle>(AssetPath(Name));
		Style->Theme = FLevelVisualTheme();
		Style->Theme.bBaseColor = Style->Theme.bAccentColor = Style->Theme.bEmissiveColor = Style->Theme.bLightTint = true;
		Style->Theme.BaseColor = Base;
		Style->Theme.AccentColor = Accent;
		Style->Theme.EmissiveColor = Emissive;
		Style->Theme.LightTint = Light;
		Style->BlendWeight = 0.6f;
		Style->Encounter = nullptr;
		return Style;
	}

	/** DA_Encounter_<Name> with these enemies (BiomeSettings R6a); the style fights it. */
	ULevelEncounter* MakeEncounter(ULevelArenaStyle& Style, const TCHAR* Name, const TArray<FLevelEncounterEnemy>& Enemies)
	{
		ULevelEncounter* Encounter = HudAssetPackages::FindOrCreate<ULevelEncounter>(AssetPath(*FString::Printf(TEXT("DA_Encounter_%s"), Name)));
		Encounter->Enemies = Enemies;
		Style.Encounter = Encounter;
		return Encounter;
	}

	void SetBudget(ULevelEncounter& Encounter, const float AtMinLevel, const float AtMaxLevel)
	{
		FRichCurve* Curve = Encounter.WaveBudget.GetRichCurve();
		Curve->Reset();
		Curve->SetKeyInterpMode(Curve->AddKey(1.f, AtMinLevel), RCIM_Linear);
		Curve->SetKeyInterpMode(Curve->AddKey(100.f, AtMaxLevel), RCIM_Linear);
	}

	struct FStyles
	{
		const ULevelArenaStyle* Security = nullptr;
		const ULevelArenaStyle* Ritual = nullptr;
		const ULevelArenaStyle* Hellfire = nullptr;
		const ULevelArenaStyle* Office = nullptr;
		const ULevelArenaStyle* Market = nullptr;
		const ULevelArenaStyle* Vault = nullptr;
	};

	/** Corporate security (plain squads), occult ritual (with elite bosses from level 30), hellfire pit (more enemies). */
	/** A room's look only (LevelGenerationRules A9): no enemies, no light of its own. */
	ULevelArenaStyle* MakeRoomStyle(const TCHAR* Name, const FLinearColor& Base, const FLinearColor& Accent)
	{
		ULevelArenaStyle* Style = MakeStyle(Name, Base, Accent, FLinearColor::Black, FLinearColor::White);
		Style->Theme.bEmissiveColor = Style->Theme.bLightTint = false;
		Style->BlendWeight = 0.5f;
		HudAssetPackages::Save(*Style);
		return Style;
	}

	FStyles MakeStyles(UClass* Enemy, UClass* Elite, UMaterialInterface* DecorMaterial)
	{
		ULevelArenaStyle* Security = MakeStyle(TEXT("DA_ArenaStyle_Security"), FLinearColor(0.35f, 0.4f, 0.45f),
			FLinearColor(0.f, 0.85f, 1.f), FLinearColor(0.f, 0.08f, 0.1f), FLinearColor(0.65f, 0.9f, 1.f));
		ULevelEncounter* SecurityFight = MakeEncounter(*Security, TEXT("Security"), {MakeEnemy(Enemy, 1.f, 1.f, 1)});
		SetTiles(*Security, {MakeDecor(TEXT("BP_GreyDecor_Crate"), FVector(120.0, 120.0, 100.0), DecorMaterial, 2.f),
			MakeDecor(TEXT("BP_GreyDecor_Console"), FVector(60.0, 160.0, 140.0), DecorMaterial, 1.f)});

		ULevelArenaStyle* Ritual = MakeStyle(TEXT("DA_ArenaStyle_Ritual"), FLinearColor(0.12f, 0.06f, 0.18f),
			FLinearColor(0.7f, 0.2f, 1.f), FLinearColor(0.15f, 0.02f, 0.25f), FLinearColor(0.7f, 0.3f, 1.f));
		ULevelEncounter* RitualFight = MakeEncounter(*Ritual, TEXT("Ritual"), {MakeEnemy(Enemy, 3.f, 1.f, 1)});
		if (Elite)
		{
			RitualFight->Enemies.Add(MakeEnemy(Elite, 1.f, 4.f, 30));
		}
		SetTiles(*Ritual, {MakeDecor(TEXT("BP_GreyDecor_Pillar"), FVector(80.0, 80.0, 300.0), DecorMaterial, 2.f),
			MakeDecor(TEXT("BP_GreyDecor_Altar"), FVector(100.0, 180.0, 90.0), DecorMaterial, 1.f)});

		ULevelArenaStyle* Hellfire = MakeStyle(TEXT("DA_ArenaStyle_Hellfire"), FLinearColor(0.2f, 0.05f, 0.03f),
			FLinearColor(1.f, 0.35f, 0.f), FLinearColor(0.3f, 0.06f, 0.f), FLinearColor(1.f, 0.45f, 0.15f));
		ULevelEncounter* HellfireFight = MakeEncounter(*Hellfire, TEXT("Hellfire"), {MakeEnemy(Enemy, 1.f, 1.f, 1)});
		HellfireFight->MinWaves = 2;
		HellfireFight->MaxWaves = 3;
		SetBudget(*HellfireFight, 4.f, 14.f);
		SetTiles(*Hellfire, {MakeDecor(TEXT("BP_GreyDecor_Brazier"), FVector(100.0, 100.0, 120.0), DecorMaterial, 1.f)});

		// The enemy types (enemy tactics R21), once -run=ApplyEnemyContent made their blueprints.
		EnemyTypesContent::AddTypesToPool(*SecurityFight, EnemyTypesContent::EArenaStyle::Security);
		EnemyTypesContent::AddTypesToPool(*RitualFight, EnemyTypesContent::EArenaStyle::Ritual);
		EnemyTypesContent::AddTypesToPool(*HellfireFight, EnemyTypesContent::EArenaStyle::Hellfire);
		for (ULevelEncounter* Fight : {SecurityFight, RitualFight, HellfireFight})
		{
			HudAssetPackages::Save(*Fight);
		}
		for (ULevelArenaStyle* Style : {Security, Ritual, Hellfire})
		{
			Style->WallNicheChance = 0.15f; // niches with trigger slots (PuzzleSlots R6)
			HudAssetPackages::Save(*Style);
		}
		return {Security, Ritual, Hellfire, MakeRoomStyle(TEXT("DA_RoomStyle_Office"), FLinearColor(0.3f, 0.32f, 0.3f), FLinearColor(0.3f, 1.f, 0.6f)),
			MakeRoomStyle(TEXT("DA_RoomStyle_Market"), FLinearColor(0.3f, 0.25f, 0.12f), FLinearColor(1.f, 0.8f, 0.2f)),
			MakeRoomStyle(TEXT("DA_RoomStyle_Vault"), FLinearColor(0.08f, 0.1f, 0.16f), FLinearColor(1.f, 0.75f, 0.2f))};
	}

	FLevelArenaStyleEntry Entry(const ULevelArenaStyle* Style, const float Weight)
	{
		FLevelArenaStyleEntry Result;
		Result.Style = Style;
		Result.Weight = Weight;
		return Result;
	}

	/** The test biome's rooms in another look and another mix of arena styles. */
	ULevelBiome* MakeFoundry(const ULevelBiome& Halls, const FMaterials& Materials, const FStyles& Styles)
	{
		ULevelBiome* Foundry = HudAssetPackages::FindOrCreate<ULevelBiome>(FString::Printf(TEXT("%s/Test/DA_Biome_Foundry"), LevelGenContent::Root));
		Foundry->DisplayName = INVTEXT("Infernal Foundry");
		Foundry->Rooms = Halls.Rooms;
		Foundry->LootTable = Halls.LootTable;
		Foundry->Theme = MakeBiomeTheme(Materials, FLinearColor(0.22f, 0.1f, 0.07f), FLinearColor(1.f, 0.4f, 0.05f), FLinearColor(1.f, 0.75f, 0.55f));
		Foundry->Rooms.BigArenaStyles = {Entry(Styles.Hellfire, 2.f), Entry(Styles.Ritual, 1.f)};
		Foundry->Rooms.SmallArenaStyles = {Entry(Styles.Ritual, 1.f), Entry(Styles.Hellfire, 1.f)};
		// The same offices, sooty here (LevelGenerationRules A10).
		FLevelRoomStyleOverride SootyOffice;
		SootyOffice.Style = Styles.Office;
		SootyOffice.Theme.bBaseColor = SootyOffice.Theme.bAccentColor = true;
		SootyOffice.Theme.BaseColor = FLinearColor(0.16f, 0.12f, 0.1f);
		SootyOffice.Theme.AccentColor = FLinearColor(1.f, 0.5f, 0.15f);
		Foundry->Rooms.StyleOverrides = {SootyOffice};
		HudAssetPackages::Save(*Foundry);
		return Foundry;
	}

	/** Level 1 in the halls only, then both biomes. */
	URunDefinition* MakeRun(const ULevelBiome& Halls, const ULevelBiome& Foundry)
	{
		URunDefinition* Run = HudAssetPackages::FindOrCreate<URunDefinition>(AssetPath(TEXT("DA_Run_Default")));
		Run->Levels.Reset();
		for (int32 Index = 0; Index < RunLevels.Num(); ++Index)
		{
			FRunLevel& Level = Run->Levels.AddDefaulted_GetRef();
			Level.Level = RunLevels[Index];
			Level.Biomes.Add({&Halls, 1.f});
			if (Index > 0)
			{
				Level.Biomes.Add({&Foundry, 1.f});
			}
		}
		HudAssetPackages::Save(*Run);
		return Run;
	}
}

const URunDefinition* RunContent::Apply(ULevelBiome& Biome)
{
	using namespace RunContentImpl;
	UMaterial* Surface = MakeThemeMaterial();
	const FMaterials Materials{Surface, MakeInstance(*Surface, TEXT("MI_LevelTheme_Floor"), Shade, FloorShade),
		MakeInstance(*Surface, TEXT("MI_LevelTheme_Accent"), AccentShare, 1.f)};
	UClass* Enemy = LoadClass<AEnemyCharacter>(nullptr, EnemyClass);
	if (!Enemy)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no enemy class %s"), EnemyClass);
		return nullptr;
	}
	const FStyles Styles = MakeStyles(Enemy, Biome.Rooms.BossClass.LoadSynchronous(), Materials.Accent);
	Biome.Theme = MakeBiomeTheme(Materials, FLinearColor(0.16f, 0.18f, 0.22f), FLinearColor(0.f, 0.75f, 0.9f), FLinearColor(0.85f, 0.92f, 1.f));
	Biome.Rooms.BigArenaStyles = {Entry(Styles.Security, 2.f), Entry(Styles.Ritual, 1.f)};
	Biome.Rooms.SmallArenaStyles = {Entry(Styles.Security, 1.f), Entry(Styles.Hellfire, 1.f)};
	// Every room gets a style (LevelGenerationRules A9).
	Biome.Rooms.NormalRoomStyles = {Entry(Styles.Office, 1.f)};
	Biome.Rooms.ShopStyles = {Entry(Styles.Market, 1.f)};
	Biome.Rooms.RewardRoomStyles = {Entry(Styles.Vault, 1.f)};
	Biome.Rooms.StyleOverrides.Reset();
	ArenaPuzzlesContent::Fill(Biome.Rooms, Materials.Accent, MakeLitInstance(*Surface));
	HudAssetPackages::Save(Biome);
	const URunDefinition* Run = MakeRun(Biome, *MakeFoundry(Biome, Materials, Styles));
	const TArray<FString> Problems = RunLevels::Validate(*Run);
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: run %s: %s"), *Run->GetName(), *Problem);
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: run %s: %d levels, validator: %s"), *Run->GetName(), Run->Levels.Num(),
		Problems.IsEmpty() ? TEXT("ok") : TEXT("problems found"));
	return Problems.IsEmpty() ? Run : nullptr;
}

#endif
