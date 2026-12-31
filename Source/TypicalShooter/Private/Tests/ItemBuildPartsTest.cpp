// Where the final numbers of a build come from (ItemUpgrades R32, R39). No world.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildPartsTest
{
	using namespace ItemBuildFixture;

	void TestParts(FAutomationTestBase& Test, const TCHAR* What, const FItemBuildValues& Values, const TCHAR* Name, const TArray<FItemValuePart>& Expected)
	{
		const TArray<FItemValuePart> Parts = Values.Parts.FindRef(Property(Name));
		if (!Test.TestEqual(FString(What) + TEXT(": count of parts"), Parts.Num(), Expected.Num()))
		{
			return;
		}
		for (int32 Index = 0; Index < Parts.Num(); ++Index)
		{
			const FItemValuePart& Part = Parts[Index];
			Test.TestTrue(FString::Printf(TEXT("%s: part %d"), What, Index), Part.Source == Expected[Index].Source && Part.Node == Expected[Index].Node
				&& Part.Kind == Expected[Index].Kind && FMath::IsNearlyEqual(Part.Value, Expected[Index].Value));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildPartsTest, "TypicalShooter.ItemBuild.Solver.PartsOfANumber", ItemBuildFixture::Flags)
bool FItemBuildPartsTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildPartsTest;
	FItem Gun(TEXT("Weapon"), { GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Power")) });
	Gun.Own(TEXT("Power"), 10.f);
	Gun.Own(TEXT("Damage"), 4.f);
	FItemBaseRule& OwnRule = Gun.Build.Rules.AddDefaulted_GetRef();
	OwnRule.Contribution.Changes.Add(Change(TEXT("Damage"), 0.5f, EItemContributionKind::Share));
	FItem Rockets(TEXT("Ammo"), {});
	Rockets.Own(TEXT("Power"), 1.f);
	Rockets.Give(TEXT("Damage"), 6.f);
	FItemSupply Supply;
	Supply.Property = Property(TEXT("Power"));
	Supply.Value = 5.f;

	const TArray<FItemBuildValues> Values = SolveFrom({ Gun.At(0, 0), Rockets.At(1, 0) }, Supply);
	if (!TestEqual(TEXT("The gun and the rockets"), Values.Num(), 2))
	{
		return false;
	}
	using enum EItemValueSource;
	const EItemContributionKind Add = EItemContributionKind::Add;
	TestParts(*this, TEXT("Power of the gun"), Values[0], TEXT("Power"), { { Own, INDEX_NONE, Add, 10.f }, { Slot, INDEX_NONE, Add, 5.f } });
	TestParts(*this, TEXT("Damage"), Values[0], TEXT("Damage"), { { Own, INDEX_NONE, Add, 4.f }, { Upgrade, 1, Add, 6.f },
		{ Rule, INDEX_NONE, EItemContributionKind::Share, 0.5f } });
	TestParts(*this, TEXT("Power of the rockets"), Values[1], TEXT("Power"), { { Own, INDEX_NONE, Add, 1.f }, { Base, 0, Add, 15.f } });

	Rockets.Build.Contributions[0].Changes[0].Value = -20.f;
	TestParts(*this, TEXT("Damage under the limit"), SolveFrom({ Gun.At(0, 0), Rockets.At(1, 0) })[0], TEXT("Damage"), { { Own, INDEX_NONE, Add, 4.f },
		{ Upgrade, 1, Add, -20.f }, { Rule, INDEX_NONE, EItemContributionKind::Share, 0.5f }, { Limit, INDEX_NONE, Add, 24.f } });
	return true;
}

#endif
