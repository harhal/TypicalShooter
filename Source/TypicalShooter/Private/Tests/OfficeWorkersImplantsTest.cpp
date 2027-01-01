// The implants of an office worker: the one on the neck always, others by chance and by the rules of the kit (OfficeWorkers R20-R24).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/OfficeWorkersTestLooks.h"

namespace OfficeWorkersImplantsTest
{
	using namespace OfficeWorkersTest;

	int32 CountExtra(const FOfficeWorkerLook& Look)
	{
		return ExtraImplantSlots.FilterByPredicate([&Look](EOfficeWorkerSlot Slot) { return !Look.GetPart(Slot).IsNone(); }).Num();
	}

	/** How many of the looks have that many implants besides the one on the neck. */
	int32 CountWith(const TArray<FOfficeWorkerLook>& Looks, int32 Implants)
	{
		return Looks.FilterByPredicate([Implants](const FOfficeWorkerLook& Look) { return CountExtra(Look) == Implants; }).Num();
	}

	int32 CountTogether(const TArray<FOfficeWorkerLook>& Looks, EOfficeWorkerSlot SlotA, FName A, EOfficeWorkerSlot SlotB, FName B)
	{
		return Looks.FilterByPredicate([=](const FOfficeWorkerLook& Look) { return Look.GetPart(SlotA) == A && Look.GetPart(SlotB) == B; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsNeckTest, "TypicalShooter.OfficeWorkers.Implants.Neck", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsNeckTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersImplantsTest;
	UOfficeWorkerKit* Kit = MakeKit();
	TestEqual(TEXT("Everybody has the neck implant"), Count(PickMany(*Kit), EOfficeWorkerSlot::NeckImplant, TEXT("Neck")), Seeds);
	Kit->NoImplantChance = 1.f;
	const TArray<FOfficeWorkerLook> Looks = PickMany(*Kit);
	TestEqual(TEXT("... also when nobody has another one"), Count(Looks, EOfficeWorkerSlot::NeckImplant, TEXT("Neck")), Seeds);
	TestEqual(TEXT("... and nobody has"), CountWith(Looks, 0), Seeds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsChancesTest, "TypicalShooter.OfficeWorkers.Implants.Chances", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsChancesTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersImplantsTest;
	UOfficeWorkerKit* Kit = MakeKit();
	const TArray<FOfficeWorkerLook> Looks = PickMany(*Kit);
	TestTrue(TEXT("The same seeds give the same implants"), Looks == PickMany(*Kit));
	const float Tolerance = 0.08f * Seeds;
	TestNearlyEqual(TEXT("As many without another implant as the chance says"), static_cast<float>(CountWith(Looks, 0)), Kit->NoImplantChance * Seeds, Tolerance);
	TestNearlyEqual(TEXT("... and with two"), static_cast<float>(CountWith(Looks, 2)), (1.f - Kit->NoImplantChance) * Kit->SecondImplantChance * Seeds, Tolerance);
	TestTrue(TEXT("Some have two"), CountWith(Looks, 2) > 0);
	for (const EOfficeWorkerSlot Slot : ExtraImplantSlots)
	{
		for (const FOfficeWorkerWearable& Implant : Kit->GetWearables(Slot))
		{
			TestTrue(Implant.Name.ToString() + TEXT(" is picked"), Count(Looks, Slot, Implant.Name) > 0);
		}
	}

	Kit->NoImplantChance = 0.f;
	Kit->SecondImplantChance = 0.f;
	TestEqual(TEXT("Exactly one for everybody"), CountWith(PickMany(*Kit), 1), Seeds);
	Kit->SecondImplantChance = 1.f;
	TestEqual(TEXT("Exactly two for everybody"), CountWith(PickMany(*Kit), 2), Seeds);
	Kit->EyeImplants[0].Weight = 0.f;
	TestEqual(TEXT("An implant without weight is never picked"), Count(PickMany(*Kit), EOfficeWorkerSlot::EyeImplant, TEXT("BlackEye")), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsForbiddenTest, "TypicalShooter.OfficeWorkers.Implants.Forbidden", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsForbiddenTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersImplantsTest;
	UOfficeWorkerKit* Kit = MakeKit();
	Kit->NoImplantChance = 0.f;
	Kit->SecondImplantChance = 1.f;
	const auto TestPairs = [this](const TArray<FOfficeWorkerLook>& Looks)
	{
		TestEqual(TEXT("No temple plate under a hat"), CountTogether(Looks, EOfficeWorkerSlot::HeadImplant, TEXT("Temple"), EOfficeWorkerSlot::Accessory, TEXT("Hat")), 0);
		TestEqual(TEXT("No skull plates under the hair"), CountTogether(Looks, EOfficeWorkerSlot::HeadImplant, TEXT("Skull"), EOfficeWorkerSlot::Hair, TEXT("CommonHair")), 0);
		TestEqual(TEXT("No jaw under a long beard"), CountTogether(Looks, EOfficeWorkerSlot::JawImplant, TEXT("Jaw"), EOfficeWorkerSlot::Beard, TEXT("LongBeard")), 0);
	};
	TestPairs(PickMany(*Kit));

	// The implant is set first, the parts picked later go with it.
	const TArray<FOfficeWorkerLook> Skulls = PickMany(*Kit, {{EOfficeWorkerSlot::HeadImplant, TEXT("Skull")}, {EOfficeWorkerSlot::JawImplant, TEXT("Jaw")}});
	TestEqual(TEXT("The implant set by hand stays"), Count(Skulls, EOfficeWorkerSlot::HeadImplant, TEXT("Skull")), Seeds);
	TestPairs(Skulls);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsBodiesTest, "TypicalShooter.OfficeWorkers.Implants.Bodies", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsBodiesTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersImplantsTest;
	UOfficeWorkerKit* Kit = MakeKit();
	Kit->NoImplantChance = 0.f;
	for (const FOfficeWorkerLook& Look : PickMany(*Kit))
	{
		const bool bRolledSleeves = Look.Body == TEXT("Woman") || Look.Body == TEXT("Anybody");
		TestFalse(TEXT("The forearm is only for its bodies"), Look.ArmImplant == TEXT("Forearm") && !bRolledSleeves);
	}
	for (const FOfficeWorkerLook& Look : PickMany(*Kit, {{EOfficeWorkerSlot::ArmImplant, TEXT("Forearm")}}))
	{
		TestTrue(TEXT("The body is picked to go with the arm set by hand"), Look.Body == TEXT("Woman") || Look.Body == TEXT("Anybody"));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsHandSetTest, "TypicalShooter.OfficeWorkers.Implants.HandSet", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsHandSetTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersImplantsTest;
	const UOfficeWorkerKit* Kit = MakeKit();
	const TArray<FOfficeWorkerLook> Free = PickMany(*Kit);
	for (const FName Eye : {FName(TEXT("BlackEye")), FName()})
	{
		const TArray<FOfficeWorkerLook> Looks = PickMany(*Kit, {{EOfficeWorkerSlot::EyeImplant, Eye}});
		for (int32 Seed = 0; Seed < Seeds; ++Seed)
		{
			FOfficeWorkerLook Expected = Free[Seed];
			Expected.EyeImplant = Eye;
			TestTrue(TEXT("Only the implant set by hand changes"), Looks[Seed] == Expected);
		}
	}
	const TArray<FOfficeWorkerLook> Odd = PickMany(*Kit, {{EOfficeWorkerSlot::Body, TEXT("Man")}, {EOfficeWorkerSlot::ArmImplant, TEXT("Forearm")}});
	TestEqual(TEXT("The hand wins over the rules"), Count(Odd, EOfficeWorkerSlot::ArmImplant, TEXT("Forearm")), Seeds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersImplantsKeepLooksTest, "TypicalShooter.OfficeWorkers.Implants.KeepLooks", OfficeWorkersTest::Flags)
bool FOfficeWorkersImplantsKeepLooksTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersImplantsTest;
	UOfficeWorkerKit* Kit = MakeKit();
	const TArray<FOfficeWorkerLook> With = PickMany(*Kit);
	Kit->NeckImplants.Empty();
	Kit->NoImplantChance = 1.f;
	const TArray<FOfficeWorkerLook> Without = PickMany(*Kit);
	for (int32 Seed = 0; Seed < Seeds; ++Seed)
	{
		FOfficeWorkerLook Bare = With[Seed];
		Bare.NeckImplant = NAME_None;
		for (const EOfficeWorkerSlot Slot : ExtraImplantSlots)
		{
			Bare.SetPart(Slot, NAME_None);
		}
		TestTrue(TEXT("The implants change nothing else"), Bare == Without[Seed]);
	}
	return true;
}

#endif
