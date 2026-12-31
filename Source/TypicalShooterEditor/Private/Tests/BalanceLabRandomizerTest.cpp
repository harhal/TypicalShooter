// Random setups of the balance lab (BalanceLab R13-R16, R24).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/BalanceLabModel.h"
#include "BalanceLab/BalanceRandomizer.h"
#include "HhGridFunctions.h"
#include "Loot/LootTable.h"
#include "Tests/ItemAbilityFixture.h"
#include "Tests/ShieldItemFixture.h"
#include "Tests/ShootingTestFixture.h"

namespace BalanceLabRandomizerTest
{
	bool AreSame(const TArray<FBalancePresetItem>& A, const TArray<FBalancePresetItem>& B)
	{
		bool bSame = A.Num() == B.Num();
		for (int32 Index = 0; bSame && Index < A.Num(); ++Index)
		{
			bSame = A[Index].Item == B[Index].Item && A[Index].Rarity == B[Index].Rarity && A[Index].Seed == B[Index].Seed
				&& A[Index].Location == B[Index].Location && A[Index].Rotation == B[Index].Rotation;
		}
		return bSame;
	}

	float Score(const UBalancePreset& Preset) { return BalanceRandomizer::GetScore(BalanceSetup::Resolve(Preset.MakeItems(Preset.LootLevel))); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabRandomizerSetupTest, "TypicalShooter.BalanceLab.Randomizer.Setup", ShootingTest::Flags)
bool FBalanceLabRandomizerSetupTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabRandomizerTest;
	FBalanceLabModel Model;
	UBalancePreset& Preset = Model.GetPreset();
	Preset.LootLevel = 20;
	const ULootTable* Table = Model.GetRandomizer().LootTable;
	if (!TestNotNull(TEXT("A loot table to roll from"), Table))
	{
		return false;
	}
	const float Start = Score(Preset);
	const UBalancePreset* Origin = DuplicateObject<UBalancePreset>(&Preset, GetTransientPackage());
	int32 NumBetter = 0;
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		UBalancePreset* Rolled = DuplicateObject<UBalancePreset>(Origin, GetTransientPackage());
		BalanceRandomizer::RollInto(*Rolled, *Table, 8, Seed);
		TestEqual(TEXT("A usable preset"), Rolled->FindProblems().Num(), 0);
		TestTrue(TEXT("Rolled items stay assets to roll"), Rolled->DependsOnLootLevel());
		TestTrue(TEXT("Never worse than the starting layout"), Score(*Rolled) >= Start - 0.01f);
		NumBetter += Score(*Rolled) > Start * 1.05f ? 1 : 0;
		UBalancePreset* Again = DuplicateObject<UBalancePreset>(Origin, GetTransientPackage());
		BalanceRandomizer::RollInto(*Again, *Table, 8, Seed);
		TestTrue(TEXT("The same seed gives the same setup"), AreSame(Rolled->Items, Again->Items));
	}
	TestTrue(TEXT("The loot is put to use"), NumBetter >= 3);

	UBalancePreset* Crowded = DuplicateObject<UBalancePreset>(Origin, GetTransientPackage());
	Crowded->GridRadius = 2;
	BalanceRandomizer::RollInto(*Crowded, *Table, 30, 1);
	TestEqual(TEXT("What has no room is left out"), Crowded->Items.Num(), UHhGridFunctions::GetHexSpiralLength(Crowded->GridRadius));
	TestEqual(TEXT("... the rest lies in different cells"), Crowded->FindProblems().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabRandomizerOwnSlotTest, "TypicalShooter.BalanceLab.Randomizer.ItemsFindTheirSlots", ShootingTest::Flags)
bool FBalanceLabRandomizerOwnSlotTest::RunTest(const FString& Parameters)
{
	const auto Aside = [](const FItemBuild_ItemFragment& Build, const FHhAxialCoord& Cell)
	{
		FBalanceSetupItem Item;
		Item.Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FItemBuild_ItemFragment>(Build));
		Item.Location = Cell;
		return Item;
	};
	ItemBuildFixture::FItem Gun(TEXT("Weapon"), {});
	Gun.Own(TEXT("Damage"), 1000.f);
	Gun.Build.Ability = UTestItemAttackAbility::StaticClass();
	const TArray<FBalanceSetupItem> Items = { Aside(Gun.Build, FHhAxialCoord(5, 0)), Aside(ItemBuildFixture::MakeShield().Build, FHhAxialCoord(-5, 0)) };
	for (int32 Seed = 1; Seed <= 5; ++Seed)
	{
		const FBalanceSetupStats Stats = BalanceSetup::Resolve(BalanceRandomizer::Arrange(Items, 5, Seed));
		TestEqual(TEXT("The weapon lies in its slot"), Stats.Weapon ? Stats.Weapon->Stats.Damage.GetTotal() : 0.f, 1000.f);
		TestTrue(TEXT("The shield too"), Stats.ItemShield.IsSet());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabRandomizerSpreadTest, "TypicalShooter.BalanceLab.Randomizer.Spread", ShootingTest::Flags)
bool FBalanceLabRandomizerSpreadTest::RunTest(const FString& Parameters)
{
	FBalanceLabModel Model;
	TestTrue(TEXT("Off at first"), Model.GetSpread().IsEmpty());
	const double Start = FPlatformTime::Seconds();
	Model.SetShowSpread(true);
	AddInfo(FString::Printf(TEXT("First spread: %.0f ms"), (FPlatformTime::Seconds() - Start) * 1000.0));
	const TArray<FBalanceSpreadPoint> Spread = Model.GetSpread();
	if (!TestTrue(TEXT("Points along the axis"), Spread.Num() >= 8))
	{
		return false;
	}
	TestTrue(TEXT("... from end to end"), Spread[0].X == Model.GetCurrent().Curve[0].X && Spread.Last().X == Model.GetCurrent().Curve.Last().X);
	for (const FBalanceSpreadPoint& Point : Spread)
	{
		TestTrue(TEXT("In order"), *Point.Low <= *Point.Median && *Point.Median <= *Point.High);
	}
	Model.SetAccuracy(0.9f);
	TestTrue(TEXT("The aim is common"), *Model.GetSpread().Last().Median < *Spread.Last().Median);
	Model.SetAccuracy(0.5f);
	TestEqual(TEXT("The same seed gives the same spread"), *Model.GetSpread()[3].Median, *Spread[3].Median);
	Model.SetShowSpread(false);
	TestTrue(TEXT("Off again"), Model.GetSpread().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabRandomizerModelTest, "TypicalShooter.BalanceLab.Randomizer.RollAndLoad", ShootingTest::Flags)
bool FBalanceLabRandomizerModelTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabRandomizerTest;
	FBalanceLabModel Model;
	Model.RollSetup();
	const TArray<FBalancePresetItem> First = Model.GetPreset().Items;
	const TOptional<float> Value = Model.GetCurrent().Values[10];
	const TStrongObjectPtr<UBalancePreset> Saved(DuplicateObject<UBalancePreset>(&Model.GetPreset(), GetTransientPackage()));
	Model.RollSetup();
	TestFalse(TEXT("Another roll, another setup"), AreSame(First, Model.GetPreset().Items));
	Model.LoadPreset(*Saved);
	TestTrue(TEXT("The loaded setup is back"), AreSame(First, Model.GetPreset().Items) && Model.GetCurrent().Values[10] == Value);
	TestTrue(TEXT("... as a copy"), &Model.GetPreset() != Saved.Get());
	return true;
}

#endif
