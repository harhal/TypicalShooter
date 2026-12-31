// Presets of the balance lab (BalanceLab R1, R3, R0a, R17): items, loot level, the character's own set, the fight.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetRegistry/AssetRegistryModule.h"
#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalancePreset.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Loot/LootGenerator.h"
#include "Shooting/HealthComponent.h"
#include "Tests/LootTestFixture.h"
#include "BalanceLabPresetItems.h"
#include "Tests/StartingItemsTestContent.h"
#include "TypicalShooterCharacter.h"
#include "Tests/TestEnemies.h"

namespace BalanceLabPresetTest
{
	FBalancePresetItem FixedItem(const FHhAxialCoord& Location)
	{
		FBalancePresetItem Item;
		Item.Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FInfo_ItemFragment>(FInfo_ItemFragment()));
		Item.Location = Location;
		return Item;
	}

	FBalancePresetItem RolledItem(UItemDefinition* Asset, const FHhAxialCoord& Location)
	{
		FBalancePresetItem Item;
		Item.Item = Asset;
		Item.Seed = 7;
		Item.Location = Location;
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabPresetLootLevelTest, "TypicalShooter.BalanceLab.Preset.LootLevel", LootTestFixture::Flags)
bool FBalanceLabPresetLootLevelTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabPresetTest;
	UItemDefinition* Asset = NewObject<UItemDefinition>();
	Asset->Manifest = ItemBuildFixture::Manifest(ItemBuildFixture::FItem(TEXT("Weapon"), {}));
	FLootVariety_ItemFragment Variety;
	for (const EHexFace Face : { EHexFace::Right, EHexFace::Left, EHexFace::TopLeft })
	{
		Variety.PortLayouts.AddDefaulted_GetRef().Ports.Add(ItemBuildFixture::Port(Face, TEXT("Power")));
	}
	Asset->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FLootVariety_ItemFragment>(Variety));
	UBalancePreset* Preset = NewObject<UBalancePreset>();
	Preset->Items = { FixedItem(FHhAxialCoord(1, 0)) };
	TestFalse(TEXT("Fixed items do not depend on the level"), Preset->DependsOnLootLevel());
	Preset->Items.Add(RolledItem(Asset, FHhAxialCoord(0, 0)));
	Preset->Items[1].Rotation = 2;
	TestTrue(TEXT("Rolled ones do"), Preset->DependsOnLootLevel());

	const TArray<FBalanceSetupItem> Low = Preset->MakeItems(1);
	const TArray<FBalanceSetupItem> High = Preset->MakeItems(60);
	if (!TestEqual(TEXT("Items"), Low.Num(), 2) || !TestEqual(TEXT("Items at the higher level"), High.Num(), 2))
	{
		return false;
	}
	TestTrue(TEXT("Cell and rotation are kept"), Low[1].Location == FHhAxialCoord(0, 0) && Low[1].Rotation == 2);
	const FLootOrigin_ItemFragment* Origin = High[1].Manifest.GetFragmentOfType<FLootOrigin_ItemFragment>();
	if (TestNotNull(TEXT("A rolled item knows its origin"), Origin))
	{
		TestEqual(TEXT("Rolled for the asked level"), Origin->Level, 60);
		TestEqual(TEXT("... with the preset's seed"), Origin->Seed, 7);
	}
	const auto FaceOf = [](const FBalanceSetupItem& Item) { return Item.Manifest.GetFragmentOfType<FItemBuild_ItemFragment>()->Ports[0].Face; };
	TestEqual(TEXT("The same seed gives the same ports on every level"), FaceOf(High[1]), FaceOf(Low[1]));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabPresetStartingItemsTest, "TypicalShooter.BalanceLab.Preset.StartingItems", LootTestFixture::Flags)
bool FBalanceLabPresetStartingItemsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabPresetTest;
	UBalancePreset* Preset = NewObject<UBalancePreset>();
	TestEqual(TEXT("Health without a character"), Preset->GetPlayerHealth(), UBalanceLabSettings::Get().PlayerHealth);
	Preset->Character = LoadClass<ATypicalShooterCharacter>(nullptr, StartingItemsTest::CharacterPath);
	if (!TestNotNull(TEXT("The player's class"), Preset->Character.Get()))
	{
		return false;
	}
	TestEqual(TEXT("The character's health"), Preset->GetPlayerHealth(),
		Preset->Character.GetDefaultObject()->FindComponentByClass<UHealthComponent>()->MaxHealth);
	TestTrue(TEXT("Its items only when asked for"), Preset->MakeItems(1).IsEmpty());

	Preset->bUseStartingItems = true;
	const TArray<FStartingInventoryItem> Expected = StartingItemsTest::Get();
	const TArray<FBalanceSetupItem> Items = Preset->MakeItems(1);
	TestEqual(TEXT("Every starting item"), Items.Num(), Expected.Num());
	const FBalanceSetupStats Stats = BalanceSetup::Resolve(Items);
	TestTrue(TEXT("The starting set shoots"), Stats.Weapon.IsSet());
	TestTrue(TEXT("It has a usable preset"), Preset->FindProblems().Num() == 1); // no fight yet

	Preset->Items = { FixedItem(Expected.Last().Location) };
	const TArray<FBalanceSetupItem> Replaced = Preset->MakeItems(1);
	TestEqual(TEXT("An own item takes the place of the starting one"), Replaced.Num(), Expected.Num());
	const FBalanceSetupItem* Own = Replaced.FindByPredicate([&Expected](const FBalanceSetupItem& Item) { return Item.Location == Expected.Last().Location; });
	TestTrue(TEXT("... it lies there"), Own && Own->Manifest.Fragments.Num() == 1 && Own->Manifest.GetFragmentOfType<FInfo_ItemFragment>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabPresetFightTest, "TypicalShooter.BalanceLab.Preset.Fight", LootTestFixture::Flags)
bool FBalanceLabPresetFightTest::RunTest(const FString& Parameters)
{
	UBalancePreset* Preset = NewObject<UBalancePreset>();
	FEnemyWaveEntry& Entry = Preset->Waves.AddDefaulted_GetRef().Enemies.AddDefaulted_GetRef();
	Entry.EnemyClass = ATestEnemy::StaticClass();
	Entry.Count = 3;
	const FBalanceEncounter Own = Preset->MakeEncounter(20);
	TestEqual(TEXT("The asked level"), Own.Level, 20);
	TestTrue(TEXT("The preset's waves"), Own.Waves.Num() == 1 && Own.Waves[0].Enemies.Num() == 1 && Own.Waves[0].Enemies[0].Count == 3);

	ULevelEncounter* Encounter = NewObject<ULevelEncounter>();
	Encounter->Enemies.AddDefaulted_GetRef().EnemyClass = ATestEnemy::StaticClass();
	Encounter->MinWaves = 4;
	Encounter->MaxWaves = 4;
	Preset->Encounter = Encounter;
	TestEqual(TEXT("An encounter's waves come first"), Preset->MakeEncounter(20).Waves.Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabPresetProblemsTest, "TypicalShooter.BalanceLab.Preset.Problems", LootTestFixture::Flags)
bool FBalanceLabPresetProblemsTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabPresetTest;
	UBalancePreset* Preset = NewObject<UBalancePreset>();
	Preset->GridRadius = 2;
	Preset->Waves.AddDefaulted_GetRef().Enemies.AddDefaulted_GetRef().EnemyClass = ATestEnemy::StaticClass();
	Preset->Items = { FixedItem(FHhAxialCoord(0, 0)), FixedItem(FHhAxialCoord(1, 0)) };
	TestEqual(TEXT("Nothing wrong"), Preset->FindProblems().Num(), 0);
	Preset->Items[1].Location = FHhAxialCoord(0, 0);
	TestEqual(TEXT("Two items in one cell"), Preset->FindProblems().Num(), 1);
	Preset->Items[1].Location = FHhAxialCoord(3, 0);
	TestEqual(TEXT("Outside the grid"), Preset->FindProblems().Num(), 1);
	Preset->Items[1] = FBalancePresetItem();
	Preset->Items[1].Location = FHhAxialCoord(1, 0);
	TestEqual(TEXT("An empty item"), Preset->FindProblems().Num(), 1);
	Preset->Items.SetNum(1);
	Preset->bUseStartingItems = true;
	TestEqual(TEXT("Starting items of nobody"), Preset->FindProblems().Num(), 1);
	Preset->bUseStartingItems = false;
	Preset->Waves.Reset();
	TestEqual(TEXT("Nobody to fight"), Preset->FindProblems().Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabPresetAssetsTest, "TypicalShooter.BalanceLab.Preset.AssetsAreValid", LootTestFixture::Flags)
bool FBalanceLabPresetAssetsTest::RunTest(const FString& Parameters)
{
	TArray<FAssetData> Assets;
	FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetsByClass(UBalancePreset::StaticClass()->GetClassPathName(), Assets);
	TestFalse(TEXT("There are presets"), Assets.IsEmpty());
	for (const FAssetData& Asset : Assets)
	{
		const FString Name = Asset.AssetName.ToString();
		const UBalancePreset* Preset = Cast<UBalancePreset>(Asset.GetAsset());
		if (!TestNotNull(*Name, Preset))
		{
			continue;
		}
		TestTrue(*FString::Printf(TEXT("%s: in the presets' folder"), *Name), Asset.PackagePath.ToString().StartsWith(TEXT("/Game/Balance/Presets/")));
		TestEqual(*FString::Printf(TEXT("%s: %s"), *Name, *FString::Join(Preset->FindProblems(), TEXT("; "))), Preset->FindProblems().Num(), 0);
		TestFalse(*FString::Printf(TEXT("%s: its note names it on the chart"), *Name), Preset->Note.IsEmptyOrWhitespace());
		TestTrue(*FString::Printf(TEXT("%s: has a working weapon"), *Name), BalanceSetup::Resolve(Preset->MakeItems(Preset->LootLevel)).Weapon.IsSet());
	}
	return true;
}

#endif
