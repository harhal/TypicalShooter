// Grey box content of the run (Run R18), run by -run=ApplyLevelGenContent after the grey tiles: the theme material
// (M_LevelTheme: base / accent / emissive parameters), biome themes, the grey room styles (three arena styles with grey
// box decor and their encounters), a second biome and DA_Run_Default (6 levels at 1, 10, 20, 30, 40, 50).

#include "LevelGen/LevelGenContentUtils.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyTypesContent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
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
#include "UI/Style/ItemIcons.h"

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
		Lerp->A.Connect(0, AddColor(*Material, FLevelThemeColors::BaseParameter, FLinearColor::Gray));
		Lerp->B.Connect(0, AddColor(*Material, FLevelThemeColors::AccentParameter, FLinearColor::White));
		Lerp->Alpha.Connect(0, AddScalar(*Material, AccentShare, 0.f));
		UMaterialExpressionMultiply* Shaded = AddExpression<UMaterialExpressionMultiply>(*Material);
		Shaded->A.Connect(0, Lerp);
		Shaded->B.Connect(0, AddScalar(*Material, Shade, 1.f));
		UMaterialEditorOnlyData* Data = Material->GetEditorOnlyData();
		Data->BaseColor.Connect(0, Shaded);
		Data->EmissiveColor.Connect(0, AddColor(*Material, FLevelThemeColors::EmissiveParameter, FLinearColor::Black));
		Material->SetUsageByFlag(MATUSAGE_SkeletalMesh, true); // enemy bodies (UEnemyLookComponent::bTintBodyMesh)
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
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FLevelThemeColors::AccentParameter), FLinearColor(1.f, 0.75f, 0.2f));
		Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FLevelThemeColors::EmissiveParameter), FLinearColor(4.f, 2.6f, 0.6f));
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

	/** DA_Theme_<Name>: the master material with these colours, the sun's tint (BiomeSettings R4). */
	ULevelTheme* MakeTheme(const TCHAR* Name, const FMaterials& Materials, const FLinearColor& Base, const FLinearColor& Accent, const FLinearColor& Light)
	{
		ULevelTheme* Theme = HudAssetPackages::FindOrCreate<ULevelTheme>(AssetPath(*FString::Printf(TEXT("DA_Theme_%s"), Name)));
		Theme->ThemeMaterial = Materials.Surface;
		Theme->Colors = FLevelThemeColors();
		Theme->Colors.bBaseColor = Theme->Colors.bAccentColor = Theme->Colors.bEmissiveColor = true;
		Theme->Colors.BaseColor = Base;
		Theme->Colors.AccentColor = Accent;
		Theme->Colors.EmissiveColor = FLinearColor::Black;
		Theme->bLightTint = true;
		Theme->LightTint = Light;
		HudAssetPackages::Save(*Theme);
		return Theme;
	}

	/** Darker floors and accent doorways / ramps over the theme's material: the grey rooms' contrast (art direction). */
	void SetGreyMaterials(ULevelRoomStyle& Style, const FMaterials& Materials)
	{
		LevelGenContent::SetMaterialOverrides(Style, {{ELevelTileRole::Floor, Materials.Floor}, {ELevelTileRole::Floor, Materials.Floor},
			{ELevelTileRole::Doorway, Materials.Accent}, {ELevelTileRole::Elevator, Materials.Accent}, {ELevelTileRole::Cover, Materials.Accent},
			{ELevelTileRole::Cover, Materials.Accent}});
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

	/** DA_Encounter_<Name> with these enemies (BiomeSettings R6a). */
	ULevelEncounter* MakeEncounter(const TCHAR* Name, const TArray<FLevelEncounterEnemy>& Enemies)
	{
		ULevelEncounter* Encounter = HudAssetPackages::FindOrCreate<ULevelEncounter>(AssetPath(*FString::Printf(TEXT("DA_Encounter_%s"), Name)));
		Encounter->Enemies = Enemies;
		return Encounter;
	}

	void SetBudget(ULevelEncounter& Encounter, const float AtMinLevel, const float AtMaxLevel)
	{
		FRichCurve* Curve = Encounter.WaveBudget.GetRichCurve();
		Curve->Reset();
		Curve->SetKeyInterpMode(Curve->AddKey(1.f, AtMinLevel), RCIM_Linear);
		Curve->SetKeyInterpMode(Curve->AddKey(100.f, AtMaxLevel), RCIM_Linear);
	}

	/** What every grey style is made with. */
	struct FGreyContext
	{
		const ULevelTileSet* Set = nullptr;
		FMaterials Materials;
	};

	/** DA_ArenaStyle_<Name>: the grey tiles with its own cores (DA_TileSet_ArenaStyle_<Name>), its fight. */
	ULevelArenaStyle* MakeArenaStyle(const TCHAR* Name, const FGreyContext& Grey, ULevelEncounter* Encounter, const ELevelRoomHeight Height)
	{
		const FString StyleName = FString::Printf(TEXT("DA_ArenaStyle_%s"), Name);
		ULevelArenaStyle* Style = HudAssetPackages::FindOrCreate<ULevelArenaStyle>(AssetPath(*StyleName));
		// Arena styles serve big and small arenas: their own cores, by the catalogue.
		Style->TileSet = LevelTilesContent::MakeGreyStyleSet(*Grey.Set, StyleName, ELevelRoomKind::BigArena);
		SetGreyMaterials(*Style, Grey.Materials);
		Style->Encounter = Encounter;
		// Where its enemies come from: two hatches in a small arena, four in a big one (TileOccupancy R4a).
		Style->SmallArenaSpawnTiles = 2;
		Style->BigArenaSpawnTiles = 4;
		// How high its big arenas stand (BiomeSettings R10a).
		Style->Height = Height;
		HudAssetPackages::Save(*Style);
		return Style;
	}

	/** A grey style of a room kind: the grey tiles with the cores of Kind, the grey materials. */
	template <typename T>
	T* MakeRoomStyle(const TCHAR* Name, const ELevelRoomKind Kind, const FGreyContext& Grey, TFunctionRef<void(T&)> Configure)
	{
		T* Style = HudAssetPackages::FindOrCreate<T>(AssetPath(Name));
		Style->TileSet = LevelTilesContent::MakeGreyStyleSet(*Grey.Set, Name, Kind);
		SetGreyMaterials(*Style, Grey.Materials);
		Configure(*Style);
		HudAssetPackages::Save(*Style);
		return Style;
	}

	struct FStyles
	{
		const ULevelArenaStyle* Security = nullptr;
		const ULevelArenaStyle* Ritual = nullptr;
		const ULevelArenaStyle* Hellfire = nullptr;
	};

	/** Corporate security (plain squads), occult ritual (with elite bosses from level 30), hellfire pit (more enemies). */
	FStyles MakeArenaStyles(const FGreyContext& Grey, UClass* Enemy, UClass* Elite)
	{
		ULevelEncounter* SecurityFight = MakeEncounter(TEXT("Security"), {MakeEnemy(Enemy, 1.f, 1.f, 1)});
		ULevelEncounter* RitualFight = MakeEncounter(TEXT("Ritual"), {MakeEnemy(Enemy, 3.f, 1.f, 1)});
		if (Elite)
		{
			RitualFight->Enemies.Add(MakeEnemy(Elite, 1.f, 4.f, 30));
		}
		ULevelEncounter* HellfireFight = MakeEncounter(TEXT("Hellfire"), {MakeEnemy(Enemy, 1.f, 1.f, 1)});
		HellfireFight->MinWaves = 2;
		HellfireFight->MaxWaves = 3;
		SetBudget(*HellfireFight, 4.f, 14.f);
		// The enemy types (enemy tactics R21), once -run=ApplyEnemyContent made their blueprints.
		EnemyTypesContent::AddTypesToPool(*SecurityFight, EnemyTypesContent::EArenaStyle::Security);
		EnemyTypesContent::AddTypesToPool(*RitualFight, EnemyTypesContent::EArenaStyle::Ritual);
		EnemyTypesContent::AddTypesToPool(*HellfireFight, EnemyTypesContent::EArenaStyle::Hellfire);
		for (ULevelEncounter* Fight : {SecurityFight, RitualFight, HellfireFight})
		{
			HudAssetPackages::Save(*Fight);
		}
		FStyles Styles;
		Styles.Security = MakeArenaStyle(TEXT("Security"), Grey, SecurityFight, ELevelRoomHeight::Tall);
		Styles.Ritual = MakeArenaStyle(TEXT("Ritual"), Grey, RitualFight, ELevelRoomHeight::TwoLayer);
		Styles.Hellfire = MakeArenaStyle(TEXT("Hellfire"), Grey, HellfireFight, ELevelRoomHeight::OneLayer);
		return Styles;
	}

	FLevelArenaStyleEntry Entry(const ULevelArenaStyle* Style, const float Weight)
	{
		FLevelArenaStyleEntry Result;
		Result.Style = Style;
		Result.Weight = Weight;
		return Result;
	}

	/** Corridors, elevators (the boss), the shop, reward rooms: grey styles shared by the grey biomes. */
	FLevelBiomeRooms MakeRooms(const FGreyContext& Grey, UClass* Boss)
	{
		FLevelBiomeRooms Rooms;
		Rooms.CorridorStyle = MakeRoomStyle<ULevelCorridorStyle>(TEXT("DA_CorridorStyle_Grey"), ELevelRoomKind::Normal, Grey, [](ULevelCorridorStyle&) {});
		// The elevator's set carries the exit tile (BiomeSettings T5), not a grey style set of its own.
		ULevelElevatorStyle* ElevatorStyle = HudAssetPackages::FindOrCreate<ULevelElevatorStyle>(AssetPath(TEXT("DA_ElevatorStyle_Grey")));
		ElevatorStyle->TileSet = LevelTilesContent::MakeElevatorSet(*Grey.Set);
		SetGreyMaterials(*ElevatorStyle, Grey.Materials);
		ElevatorStyle->BossClass = Boss;
		HudAssetPackages::Save(*ElevatorStyle);
		Rooms.ElevatorStyle = ElevatorStyle;
		Rooms.ShopStyle = MakeRoomStyle<ULevelShopStyle>(TEXT("DA_ShopStyle_Market"), ELevelRoomKind::Shop, Grey, [](ULevelShopStyle&) {});
		Rooms.RewardRoomStyle = MakeRoomStyle<ULevelRoomStyle>(TEXT("DA_RewardRoomStyle_Vault"), ELevelRoomKind::Secret, Grey, [](ULevelRoomStyle&) {});
		return Rooms;
	}

	/** The test biome's rooms in another look and another mix of arena styles. */
	ULevelBiome* MakeFoundry(const ULevelBiome& Halls, const FMaterials& Materials, const FStyles& Styles)
	{
		ULevelBiome* Foundry = HudAssetPackages::FindOrCreate<ULevelBiome>(FString::Printf(TEXT("%s/Test/DA_Biome_Foundry"), LevelGenContent::Root));
		Foundry->DisplayName = INVTEXT("Infernal Foundry");
		Foundry->Icon = ItemIcons::Find(TEXT("Sulfur"));
		Foundry->Rooms = Halls.Rooms;
		Foundry->LootTable = Halls.LootTable;
		Foundry->Theme = MakeTheme(TEXT("Foundry"), Materials, FLinearColor(0.22f, 0.1f, 0.07f), FLinearColor(1.f, 0.4f, 0.05f), FLinearColor(1.f, 0.75f, 0.55f));
		Foundry->Rooms.BigArenaStyles = {Entry(Styles.Hellfire, 2.f), Entry(Styles.Ritual, 1.f)};
		Foundry->Rooms.SmallArenaStyles = {Entry(Styles.Ritual, 1.f), Entry(Styles.Hellfire, 1.f)};
		HudAssetPackages::Save(*Foundry);
		return Foundry;
	}

	/** The levels' shared shape: created with the default numbers, then never touched (it is tuned by hand). */
	const ULevelLayoutProfile* FindOrMakeLayoutProfile()
	{
		const FString Path = AssetPath(TEXT("DA_Layout_Default"));
		if (FPackageName::DoesPackageExist(Path))
		{
			return LoadObject<ULevelLayoutProfile>(nullptr, *Path);
		}
		ULevelLayoutProfile* Profile = HudAssetPackages::FindOrCreate<ULevelLayoutProfile>(Path);
		HudAssetPackages::Save(*Profile);
		return Profile;
	}

	/** Level 1 in the halls only, then both biomes; layout profiles set by hand stay. */
	URunDefinition* MakeRun(const ULevelBiome& Halls, const ULevelBiome& Foundry)
	{
		URunDefinition* Run = HudAssetPackages::FindOrCreate<URunDefinition>(AssetPath(TEXT("DA_Run_Default")));
		const TArray<FRunLevel> Old = MoveTemp(Run->Levels);
		const ULevelLayoutProfile* DefaultProfile = FindOrMakeLayoutProfile();
		Run->Levels.Reset();
		for (int32 Index = 0; Index < RunLevels.Num(); ++Index)
		{
			FRunLevel& Level = Run->Levels.AddDefaulted_GetRef();
			Level.Level = RunLevels[Index];
			Level.LayoutProfile = Old.IsValidIndex(Index) && Old[Index].LayoutProfile ? Old[Index].LayoutProfile.Get() : DefaultProfile;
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

TArray<TPair<ELevelSlotKind, TSoftClassPtr<AActor>>> RunContent::MakePuzzlePrefabs()
{
	using namespace RunContentImpl;
	UMaterial* Surface = MakeThemeMaterial();
	return ArenaPuzzlesContent::Make(MakeInstance(*Surface, TEXT("MI_LevelTheme_Accent"), AccentShare, 1.f), MakeLitInstance(*Surface));
}

const URunDefinition* RunContent::Apply(ULevelBiome& Halls, const ULevelTileSet& GreySet, UClass* Boss)
{
	using namespace RunContentImpl;
	UMaterial* Surface = MakeThemeMaterial();
	FGreyContext Grey;
	Grey.Set = &GreySet;
	Grey.Materials = {Surface, MakeInstance(*Surface, TEXT("MI_LevelTheme_Floor"), Shade, FloorShade),
		MakeInstance(*Surface, TEXT("MI_LevelTheme_Accent"), AccentShare, 1.f)};
	UClass* Enemy = LoadClass<AEnemyCharacter>(nullptr, EnemyClass);
	if (!Enemy)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no enemy class %s"), EnemyClass);
		return nullptr;
	}
	const FStyles Styles = MakeArenaStyles(Grey, Enemy, Boss);
	Halls.Theme = MakeTheme(TEXT("TestHalls"), Grey.Materials, FLinearColor(0.16f, 0.18f, 0.22f), FLinearColor(0.f, 0.75f, 0.9f), FLinearColor(0.85f, 0.92f, 1.f));
	Halls.Rooms = MakeRooms(Grey, Boss);
	Halls.Rooms.BigArenaStyles = {Entry(Styles.Security, 2.f), Entry(Styles.Ritual, 1.f)};
	Halls.Rooms.SmallArenaStyles = {Entry(Styles.Security, 1.f), Entry(Styles.Hellfire, 1.f)};
	HudAssetPackages::Save(Halls);
	const URunDefinition* Run = MakeRun(Halls, *MakeFoundry(Halls, Grey.Materials, Styles));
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
