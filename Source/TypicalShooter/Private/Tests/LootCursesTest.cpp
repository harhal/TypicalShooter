// Loot receivers of every type and cursed loot (receiver abilities R1, R20, R23): a receiver template keeps its type
// and grenade / shield base; with a curse chance it may roll one curse from its weighted list, only curses allowed for
// its type.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Curses/ReceiverCurse.h"
#include "Loot/LootGenerator.h"
#include "Tests/LootTestFixture.h"

namespace LootCursesTest
{
	ULootItemTemplate* ReceiverTemplate(const EReceiverSlot Type, const float CurseChance, const TArray<TInstancedStruct<FReceiverCurse>>& Curses)
	{
		ULootItemTemplate* Template = LootTestFixture::MakeTemplate(EPowerItemType::Receiver, {}, false);
		Template->Receiver.Type = Type;
		Template->CurseChance = CurseChance;
		for (const TInstancedStruct<FReceiverCurse>& Curse : Curses)
		{
			Template->Curses.Add({ Curse, 1.f });
		}
		return Template;
	}

	TInstancedStruct<FReceiverCurse> Knockback() { return TInstancedStruct<FReceiverCurse>::Make<FKnockbackCurse>(); }
	TInstancedStruct<FReceiverCurse> Sticky() { return TInstancedStruct<FReceiverCurse>::Make<FStickyCurse>(); }

	/** Rolled receivers for seeds 1..Count. */
	TArray<FPowerReceiverParams> Roll(const ULootItemTemplate& Template, const int32 Count)
	{
		TArray<FPowerReceiverParams> Result;
		for (int32 Seed = 1; Seed <= Count; ++Seed)
		{
			const FInventoryItemManifest Manifest = LootGenerator::Generate(Template, { 1, Seed });
			const FPowerGrid_ItemFragment* PowerGrid = LootTestFixture::PowerGridOf(Manifest);
			Result.Add(PowerGrid ? PowerGrid->Receiver : FPowerReceiverParams());
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootReceiverTypeTest, "TypicalShooter.Loot.Receivers.Type", LootTestFixture::Flags)
bool FLootReceiverTypeTest::RunTest(const FString& Parameters)
{
	using namespace LootCursesTest;
	ULootItemTemplate* Template = ReceiverTemplate(EReceiverSlot::Grenade, 0.f, {});
	Template->Receiver.Grenade.Radius = 333.f;
	Template->Receiver.Shield.Capacity = 77.f;
	const FPowerReceiverParams Rolled = Roll(*Template, 1)[0];
	TestEqual(TEXT("The template's receiver type (R1)"), Rolled.Type, EReceiverSlot::Grenade);
	TestEqual(TEXT("... its grenade base"), Rolled.Grenade.Radius, 333.f);
	TestEqual(TEXT("... and its shield base"), Rolled.Shield.Capacity, 77.f);
	TestFalse(TEXT("No curse chance: not cursed"), Rolled.Curse.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLootCursesRollTest, "TypicalShooter.Loot.Curses.Roll", LootTestFixture::Flags)
bool FLootCursesRollTest::RunTest(const FString& Parameters)
{
	using namespace LootCursesTest;
	int32 Knockbacks = 0, Stickies = 0;
	for (const FPowerReceiverParams& Rolled : Roll(*ReceiverTemplate(EReceiverSlot::Grenade, 1.f, { Knockback(), Sticky() }), 30))
	{
		Knockbacks += Rolled.Curse.GetPtr<FKnockbackCurse>() != nullptr;
		Stickies += Rolled.Curse.GetPtr<FStickyCurse>() != nullptr;
	}
	TestEqual(TEXT("A sure curse chance curses every item, one curse each (R20)"), Knockbacks + Stickies, 30);
	TestTrue(FString::Printf(TEXT("Curses are picked by weight (%d knockback, %d sticky)"), Knockbacks, Stickies), Knockbacks > 0 && Stickies > 0);

	int32 Cursed = 0;
	for (const FPowerReceiverParams& Rolled : Roll(*ReceiverTemplate(EReceiverSlot::Weapon, 0.5f, { Knockback() }), 40))
	{
		Cursed += Rolled.Curse.IsValid();
	}
	TestTrue(FString::Printf(TEXT("A half chance curses some (%d of 40)"), Cursed), Cursed > 0 && Cursed < 40);

	for (const FPowerReceiverParams& Rolled : Roll(*ReceiverTemplate(EReceiverSlot::Shield, 1.f, { Sticky(), Knockback() }), 20))
	{
		TestTrue(TEXT("A shield never gets a sticky curse (R23)"), Rolled.Curse.GetPtr<FKnockbackCurse>() != nullptr);
	}
	for (const FPowerReceiverParams& Rolled : Roll(*ReceiverTemplate(EReceiverSlot::Shield, 1.f, { Sticky() }), 5))
	{
		TestFalse(TEXT("... nor any curse if none fits"), Rolled.Curse.IsValid());
	}
	return true;
}

#endif
