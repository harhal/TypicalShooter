// The look of an office worker is a random but repeatable mix of parts that go together (OfficeWorkers R6-R10).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/OfficeWorkersTestLooks.h"

namespace OfficeWorkersLookTest
{
	using OfficeWorkersTest::Count;
	using OfficeWorkersTest::PickMany;
	using OfficeWorkersTest::Seeds;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersLookRepeatsTest, "TypicalShooter.OfficeWorkers.Look.Repeats", OfficeWorkersTest::Flags)
bool FOfficeWorkersLookRepeatsTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersLookTest;
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::MakeKit();
	const TArray<FOfficeWorkerLook> Looks = PickMany(*Kit);
	TestTrue(TEXT("The same seeds give the same looks"), Looks == PickMany(*Kit));

	for (const FOfficeWorkerBody& Body : Kit->Bodies)
	{
		TestTrue(*FString::Printf(TEXT("%s is picked"), *Body.Name.ToString()), Count(Looks, EOfficeWorkerSlot::Body, Body.Name) > 0);
	}
	for (const EOfficeWorkerSlot Slot : OfficeWorkersTest::Slots)
	{
		for (const FOfficeWorkerWearable& Part : Kit->GetWearables(Slot))
		{
			TestTrue(*FString::Printf(TEXT("%s is picked"), *Part.Name.ToString()), Count(Looks, Slot, Part.Name) > 0);
		}
	}
	TSet<int32> Clothes;
	for (const FOfficeWorkerLook& Look : Looks)
	{
		Clothes.Add(Look.Clothes);
	}
	TestTrue(TEXT("Every shade of clothes is used, and only those"), Clothes.Num() == 2 && !Clothes.Contains(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersLookGroupsTest, "TypicalShooter.OfficeWorkers.Look.Groups", OfficeWorkersTest::Flags)
bool FOfficeWorkersLookGroupsTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersLookTest;
	UOfficeWorkerKit* Kit = OfficeWorkersTest::MakeKit();
	for (const FOfficeWorkerLook& Look : PickMany(*Kit))
	{
		const bool bMale = Look.Body == TEXT("Man") || Look.Body == TEXT("BaldMan");
		const bool bFemale = Look.Body == TEXT("Woman");
		TestFalse(TEXT("Everybody has hair"), Look.Hair.IsNone());
		TestFalse(TEXT("No female hair on a male body"), bMale && Look.Hair == TEXT("FemaleBun"));
		TestFalse(TEXT("No male hair on a female body"), bFemale && Look.Hair == TEXT("MaleHair"));
		TestFalse(TEXT("No beard on a female body"), bFemale && !Look.Beard.IsNone());
		TestFalse(TEXT("The bald ring is only for its body"), Look.Hair == TEXT("BaldRing") && Look.Body != TEXT("BaldMan"));
	}

	Kit->NoGlassesChance = 1.f;
	Kit->NoAccessoryChance = 0.f;
	Kit->Accessories[1].Weight = 0.f;
	const TArray<FOfficeWorkerLook> Looks = PickMany(*Kit);
	TestEqual(TEXT("Nobody wears glasses at the full chance to go without"), Count(Looks, EOfficeWorkerSlot::Glasses, NAME_None), Seeds);
	TestEqual(TEXT("A part without weight is never picked"), Count(Looks, EOfficeWorkerSlot::Accessory, TEXT("Headphones")), 0);
	TestTrue(TEXT("... the other one is"), Count(Looks, EOfficeWorkerSlot::Accessory, TEXT("Hat")) > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersLookComplexionsTest, "TypicalShooter.OfficeWorkers.Look.Complexions", OfficeWorkersTest::Flags)
bool FOfficeWorkersLookComplexionsTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersTest;
	const UOfficeWorkerKit* Kit = MakeKit();
	const TArray<FOfficeWorkerLook> Looks = PickMany(*Kit);
	for (const FOfficeWorkerBody& Body : Kit->Bodies)
	{
		const FOfficeWorkerComplexion* Complexion = Kit->FindComplexionOf(Body.Name);
		if (!TestNotNull(*(Body.Name.ToString() + TEXT(": a complexion")), Complexion))
		{
			continue;
		}
		TSet<int32> HairColors, SkinTones;
		for (const FOfficeWorkerLook& Look : Looks.FilterByPredicate([&Body](const FOfficeWorkerLook& Each) { return Each.Body == Body.Name; }))
		{
			HairColors.Add(Look.HairColor);
			SkinTones.Add(Look.SkinTone);
			TestTrue(TEXT("The colours are of the complexion"), Complexion->HairColors.IsValidIndex(Look.HairColor) && Complexion->SkinTones.IsValidIndex(Look.SkinTone));
			TestFalse(TEXT("Coily hair is only for its complexion"), Look.Hair == TEXT("CoilyHair") && Body.Complexion != TEXT("Dark"));
		}
		TestEqual(Body.Name.ToString() + TEXT(": every hair colour is used"), HairColors.Num(), Complexion->HairColors.Num());
		TestEqual(Body.Name.ToString() + TEXT(": every skin tone is used"), SkinTones.Num(), Complexion->SkinTones.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersLookForbiddenTest, "TypicalShooter.OfficeWorkers.Look.Forbidden", OfficeWorkersTest::Flags)
bool FOfficeWorkersLookForbiddenTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersLookTest;
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::MakeKit();
	const auto TestNoPair = [this](const TArray<FOfficeWorkerLook>& Looks)
	{
		for (const FOfficeWorkerLook& Look : Looks)
		{
			TestFalse(TEXT("No bun under a hat"), Look.Hair == TEXT("FemaleBun") && Look.Accessory == TEXT("Hat"));
		}
	};
	TestNoPair(PickMany(*Kit));
	const TArray<FOfficeWorkerLook> InHats = PickMany(*Kit, {{EOfficeWorkerSlot::Accessory, TEXT("Hat")}});
	TestNoPair(InHats);
	TestEqual(TEXT("The hat set by hand stays"), Count(InHats, EOfficeWorkerSlot::Accessory, TEXT("Hat")), Seeds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersLookHandSetTest, "TypicalShooter.OfficeWorkers.Look.HandSet", OfficeWorkersTest::Flags)
bool FOfficeWorkersLookHandSetTest::RunTest(const FString& Parameters)
{
	using namespace OfficeWorkersLookTest;
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::MakeKit();
	const TArray<FOfficeWorkerLook> Free = PickMany(*Kit);

	const TArray<FOfficeWorkerLook> InGlasses = PickMany(*Kit, {{EOfficeWorkerSlot::Glasses, TEXT("RoundGlasses")}});
	for (int32 Seed = 0; Seed < Seeds; ++Seed)
	{
		FOfficeWorkerLook Expected = Free[Seed];
		Expected.Glasses = TEXT("RoundGlasses");
		TestTrue(TEXT("Only the part set by hand changes"), InGlasses[Seed] == Expected);
	}

	const TArray<FOfficeWorkerLook> Shaved = PickMany(*Kit, {{EOfficeWorkerSlot::Beard, NAME_None}});
	TestEqual(TEXT("None set by hand means without the part"), Count(Shaved, EOfficeWorkerSlot::Beard, NAME_None), Seeds);

	const TArray<FOfficeWorkerLook> Rings = PickMany(*Kit, {{EOfficeWorkerSlot::Hair, TEXT("BaldRing")}});
	TestEqual(TEXT("The body is picked to go with the hair set by hand"), Count(Rings, EOfficeWorkerSlot::Body, TEXT("BaldMan")), Seeds);

	const TArray<FOfficeWorkerLook> Odd = PickMany(*Kit, {{EOfficeWorkerSlot::Body, TEXT("Woman")}, {EOfficeWorkerSlot::Beard, TEXT("LongBeard")}});
	TestEqual(TEXT("The hand wins over the rules"), Count(Odd, EOfficeWorkerSlot::Beard, TEXT("LongBeard")), Seeds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersKitProblemsTest, "TypicalShooter.OfficeWorkers.Kit.Problems", OfficeWorkersTest::Flags)
bool FOfficeWorkersKitProblemsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("A whole kit has no problems"), OfficeWorkersTest::MakeKit()->FindProblems().Num(), 0);
	const auto TestOneProblem = [this](const TCHAR* What, TFunctionRef<void(UOfficeWorkerKit&)> Break)
	{
		UOfficeWorkerKit* Kit = OfficeWorkersTest::MakeKit();
		Break(*Kit);
		TestEqual(What, Kit->FindProblems().Num(), 1);
	};
	TestOneProblem(TEXT("A part without a mesh"), [](UOfficeWorkerKit& Kit) { Kit.Glasses[0].Mesh.Reset(); });
	TestOneProblem(TEXT("Two parts of one name"), [](UOfficeWorkerKit& Kit) { Kit.Glasses[0].Name = Kit.Glasses[1].Name; });
	TestOneProblem(TEXT("A pair with an unknown part"), [](UOfficeWorkerKit& Kit) { Kit.ForbiddenPairs[0].First = TEXT("Crown"); });
	TestOneProblem(TEXT("A part nobody wears"), [](UOfficeWorkerKit& Kit) { Kit.Beards[0].BodyGroups = 0; });
	TestOneProblem(TEXT("A body without a neck implant"), [](UOfficeWorkerKit& Kit) { Kit.NeckImplants[0].OnlyBodies = {TEXT("Man"), TEXT("BaldMan"), TEXT("Woman")}; });
	TestOneProblem(TEXT("An implant without a mesh"), [](UOfficeWorkerKit& Kit) { Kit.ArmImplants[0].Mesh.Reset(); });
	TestOneProblem(TEXT("No clothes"), [](UOfficeWorkerKit& Kit) { Kit.Clothes.Empty(); });
	TestOneProblem(TEXT("A complexion without skin tones"), [](UOfficeWorkerKit& Kit) { Kit.Complexions[0].SkinTones.Empty(); });
	TestOneProblem(TEXT("A body without a complexion"), [](UOfficeWorkerKit& Kit) { Kit.Bodies[0].Complexion = NAME_None; });
	TestOneProblem(TEXT("A part for an unknown complexion"), [](UOfficeWorkerKit& Kit) { Kit.Hair.Last().OnlyComplexions.Add(TEXT("Green")); });
	TestOneProblem(TEXT("A colour without a parameter"), [](UOfficeWorkerKit& Kit) { Kit.ColorParameters.Skin = NAME_None; });
	TestOneProblem(TEXT("A neck without a socket"), [](UOfficeWorkerKit& Kit) { Kit.Neck.PortSocket = NAME_None; });
	TestOneProblem(TEXT("A neck implant that cannot glow"), [](UOfficeWorkerKit& Kit) { Kit.Neck.Glow = 0.f; });
	UOfficeWorkerKit* NoNeck = OfficeWorkersTest::MakeKit();
	NoNeck->NeckImplants.Empty();
	TestEqual(TEXT("A kit without a neck implant: a problem of every body"), NoNeck->FindProblems().Num(), NoNeck->Bodies.Num());
	return true;
}

#endif
