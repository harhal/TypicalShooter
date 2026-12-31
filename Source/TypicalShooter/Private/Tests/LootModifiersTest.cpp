// Tests for rarity slots picking modifiers (LootGeneration R4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LootTestFixture.h"
#include "Loot/LootModifierPicker.h"
#include "Loot/LootTags.h"

namespace LootModifiersTest
{
	using namespace LootTestFixture;

	/** Picked modifiers for many seeds, as a set. */
	TSet<const ULootModifier*> PickedOverSeeds(UItemDefinition& Item, const ULootRarity* Rarity, const int32 Seeds = 60)
	{
		TSet<const ULootModifier*> Seen;
		for (int32 Seed = 0; Seed < Seeds; ++Seed)
		{
			FRandomStream Stream(Seed);
			Seen.Append(LootModifierPicker::Pick(PoolOf(Item), Rarity, Stream));
		}
		return Seen;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootModifiersSlotMatchTest, "TypicalShooter.Loot.Modifiers.SlotMatchesTagAndTier", LootTestFixture::Flags)
bool FLootModifiersSlotMatchTest::RunTest(const FString& Parameters)
{
	using namespace LootModifiersTest;
	UItemDefinition* Item = MakeItem();
	const ULootModifier* AttackT1 = MakeModifier(1, LootTags::Loot_Modifier_Attack);
	const ULootModifier* AttackT2 = MakeModifier(2, LootTags::Loot_Modifier_Attack);
	const ULootModifier* CharacterT1 = MakeModifier(1, LootTags::Loot_Modifier_Character);
	AddToPool(*Item, AttackT1);
	AddToPool(*Item, AttackT2);
	AddToPool(*Item, CharacterT1);

	TestEqual(TEXT("Attack tier 1 slot takes only the attack tier 1 modifier"),
		PickedOverSeeds(*Item, MakeRarity({{1, LootTags::Loot_Modifier_Attack}})).Array(), TArray<const ULootModifier*>{AttackT1});
	TestEqual(TEXT("Tier must be equal, not lower"),
		PickedOverSeeds(*Item, MakeRarity({{2, LootTags::Loot_Modifier_Attack}})).Array(), TArray<const ULootModifier*>{AttackT2});

	const TSet<const ULootModifier*> ParentTag = PickedOverSeeds(*Item, MakeRarity({{1, LootTags::Loot_Modifier}}));
	TestTrue(TEXT("Parent tag slot takes child-tagged modifiers"), ParentTag.Contains(AttackT1) && ParentTag.Contains(CharacterT1));
	TestFalse(TEXT("Parent tag slot still respects the tier"), ParentTag.Contains(AttackT2));

	const TSet<const ULootModifier*> AnyTag = PickedOverSeeds(*Item, MakeRarity({{1, FGameplayTag()}}));
	TestTrue(TEXT("Empty slot tag takes any tag of the tier"), AnyTag.Contains(AttackT1) && AnyTag.Contains(CharacterT1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootModifiersNoRepeatTest, "TypicalShooter.Loot.Modifiers.NoRepeatsAndSkip", LootTestFixture::Flags)
bool FLootModifiersNoRepeatTest::RunTest(const FString& Parameters)
{
	using namespace LootModifiersTest;
	UItemDefinition* Item = MakeItem();
	const ULootModifier* First = MakeModifier(1, LootTags::Loot_Modifier_Attack);
	const ULootModifier* Second = MakeModifier(1, LootTags::Loot_Modifier_Attack);
	const ULootModifier* NeverPicked = MakeModifier(1, LootTags::Loot_Modifier_Attack);
	AddToPool(*Item, First);
	AddToPool(*Item, Second);
	AddToPool(*Item, NeverPicked, 0.f);
	AddExpectedMessage(TEXT("has no modifier for slot"), EAutomationExpectedMessageFlags::Contains, 0);
	const ULootRarity* ThreeSlots =MakeRarity({{1, LootTags::Loot_Modifier_Attack}, {1, LootTags::Loot_Modifier_Attack}, {1, LootTags::Loot_Modifier_Attack}});

	for (int32 Seed = 0; Seed < 30; ++Seed)
	{
		FRandomStream Stream(Seed);
		const TArray<const ULootModifier*> Picked = LootModifierPicker::Pick(PoolOf(*Item), ThreeSlots, Stream);
		TestEqual(TEXT("The slot without a candidate is skipped"), Picked.Num(), 2);
		TestTrue(TEXT("No modifier twice"), Picked.Contains(First) && Picked.Contains(Second));
	}

	FRandomStream Stream(1);
	TestEqual(TEXT("No rarity = no modifiers"), LootModifierPicker::Pick(PoolOf(*Item), nullptr, Stream).Num(), 0);
	return true;
}

namespace LootModifiersTest
{
	/** Counts "no modifier for slot" warnings while alive. */
	struct FSkipWarningCounter : FOutputDevice
	{
		int32 Count = 0;

		FSkipWarningCounter() { GLog->AddOutputDevice(this); }
		virtual ~FSkipWarningCounter() override { GLog->RemoveOutputDevice(this); }

		virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			Count += FCString::Strstr(Text, TEXT("has no modifier for slot")) != nullptr;
		}

		int32 Flushed() { GLog->Flush(); return Count; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootModifiersEmptyPoolTest, "TypicalShooter.Loot.Modifiers.EmptyPoolIsQuiet", LootTestFixture::Flags)
bool FLootModifiersEmptyPoolTest::RunTest(const FString& Parameters)
{
	using namespace LootModifiersTest;
	const ULootRarity* Rarity = MakeRarity({{1, LootTags::Loot_Modifier_Attack}, {2, LootTags::Loot_Modifier_Attack}});
	UItemDefinition* NoPool = MakeItem();
	{
		FSkipWarningCounter Counter;
		FRandomStream Stream(1);
		TestEqual(TEXT("Empty pool gives no modifiers"), LootModifierPicker::Pick(PoolOf(*NoPool), Rarity, Stream).Num(), 0);
		TestEqual(TEXT("An item without modifiers is not a content error: no warning"), Counter.Flushed(), 0);
	}

	AddExpectedMessage(TEXT("has no modifier for slot"), EAutomationExpectedMessageFlags::Contains, 1);
	UItemDefinition* TierOneOnly = MakeItem();
	AddToPool(*TierOneOnly, MakeModifier(1, LootTags::Loot_Modifier_Attack));
	FSkipWarningCounter Counter;
	FRandomStream Stream(1);
	TestEqual(TEXT("Only the tier 1 slot is filled"), LootModifierPicker::Pick(PoolOf(*TierOneOnly), Rarity, Stream).Num(), 1);
	TestEqual(TEXT("A pool without a fitting modifier still warns"), Counter.Flushed(), 1);
	return true;
}

#endif
