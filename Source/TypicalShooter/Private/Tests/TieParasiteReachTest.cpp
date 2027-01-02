// One number, the Range of the sting's ability, says how far the tie parasite strikes from a neck (TieParasite R6): when it strikes, how far the
// blow and the ribbon go, where the worker stops. Another value in the asset moves them all.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Tests/TieParasiteCobraFixture.h"

namespace TieParasiteReachTest
{
	/** The worker walks on this far before the parasite notices that it is near enough, cm. */
	constexpr double Notice = 60.0;

	struct FSeen
	{
		double StrikesFrom = 0.0;
		double Blow = 0.0;
		double Ribbon = 0.0;
		double Stops = 0.0;
	};

	/** The worker walks up to a player who steps back once it aims, then to one who stands. */
	bool Watch(const float Range, FSeen& Seen)
	{
		const TGuardValue<float> Guard(TieParasiteCobraTest::GetSting()->Range, Range);
		const TieParasiteCobraTest::FHosted S(900.0, 0.0);
		const UTieStingComponent& Sting = *S.Parasite->GetSting();
		const auto Away = [&] { return FVector::Dist(S.Parasite->GetActorLocation(), S.Player->GetActorLocation()); };
		if (!S.IsReady() || !S.Until([&] { return Sting.GetStep() == ETieStingStep::Raised; }, 15.f))
		{
			return false;
		}
		Seen.StrikesFrom = Away();
		S.Player->SetActorLocation(S.Player->GetActorLocation() + 100.0 * (S.Player->GetActorLocation() - S.Worker->GetActorLocation()).GetSafeNormal2D());
		if (!S.Until([&] { return Sting.GetStep() == ETieStingStep::Out; }, 2.f))
		{
			return false;
		}
		Seen.Blow = Sting.GetStrikeLength();
		S.Until([&]
		{
			Seen.Ribbon = FMath::Max(Seen.Ribbon, FVector::Dist(S.Joint(TieParasiteCobraTest::Joints), Sting.GetComponentLocation()));
			return Sting.GetStep() == ETieStingStep::Rest;
		}, 2.f);
		S.F.Tick(12.f);
		Seen.Stops = FVector::Dist2D(S.Worker->GetActorLocation(), S.Player->GetActorLocation());
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteReachTest, "TypicalShooter.TieParasite.Cobra.OneNumberForTheReach", ShootingTest::Flags)
bool FTieParasiteReachTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteReachTest;
	if (!TestNotNull(TEXT("The sting from a neck"), TieParasiteCobraTest::GetSting()))
	{
		return false;
	}
	double Share = 0.0;
	for (const float Range : {250.f, 450.f})
	{
		FSeen Seen;
		if (!TestTrue(FString::Printf(TEXT("%.0f cm: it strikes"), Range), Watch(Range, Seen)))
		{
			return false;
		}
		TestTrue(FString::Printf(TEXT("%.0f cm: strikes once the player is that near, from %.0f cm"), Range, Seen.StrikesFrom), Seen.StrikesFrom <= Range && Seen.StrikesFrom > Range - Notice);
		TestEqual(FString::Printf(TEXT("%.0f cm: the blow goes no farther"), Range), Seen.Blow, static_cast<double>(Range), 1.0);
		TestTrue(FString::Printf(TEXT("%.0f cm: the ribbon goes as far, %.0f cm"), Range, Seen.Ribbon), FMath::Abs(Seen.Ribbon - Range) < 25.0);
		TestTrue(FString::Printf(TEXT("%.0f cm: the worker stops within it, at %.0f cm"), Range, Seen.Stops), Seen.Stops < Range);
		Share = Share > 0.0 ? Share : Seen.Stops / Range;
		TestEqual(FString::Printf(TEXT("%.0f cm: at the same share of it"), Range), Seen.Stops / Range, Share, 0.05);
	}
	return true;
}

#endif
