// A stunned enemy is seen to be stunned all along (push and stun R20, R20b): next to one of its type that took the same hit, its
// body is bent from soon after the blow until the stun ends, then it stands like the other again. The leech is a grey box without
// bones until its model is made (blood and leech, iteration 11).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AnyOf.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/PushTestHits.h"
#include "Tests/RockedEnemies.h"

namespace PushStunPoseTest
{
	/** Their bodies show a stagger by a clip; the others lean by the hit rocking layer. */
	const TCHAR* const ClipTypes[] = {TEXT("Caster"), TEXT("Buffer"), TEXT("Summoner")};

	bool StaggersByClip(const TCHAR* Type)
	{
		return Algo::AnyOf(ClipTypes, [Type](const TCHAR* Other) { return FCString::Strcmp(Type, Other) == 0; });
	}

	/** The furthest a bone of Stunned is from its place in Calm, cm. */
	double Bent(const AEnemyCharacter& Stunned, const AEnemyCharacter& Calm)
	{
		double Most = 0.0;
		TArray<FName> Bones;
		Stunned.GetMesh()->GetBoneNames(Bones);
		for (const FName Name : Bones)
		{
			const FString Bone = Name.ToString();
			Most = FMath::Max(Most, FVector::Dist(RockedEnemies::Bone(Stunned, *Bone).GetLocation(), RockedEnemies::Bone(Calm, *Bone).GetLocation()));
		}
		return Most;
	}

	/** The least Stunned is bent from Time after the blow until its stun of Duration is nearly over, cm; Seen lists all of them. */
	double LeastBent(const RockedEnemies::TRocked<AEnemyCharacter>& Both, float Time, float Duration, FString& Seen)
	{
		double Least = UE_BIG_NUMBER;
		Both.F.Tick(Time);
		for (; Time < Duration - 0.2f; Time += 0.25f)
		{
			const double Now = Bent(*Both.Hit, *Both.Still);
			Seen += FString::Printf(TEXT(" %.0f"), Now);
			Least = FMath::Min(Least, Now);
			Both.F.Tick(0.25f);
		}
		return Least;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunPoseTest, "TypicalShooter.Push.Stun.IsSeenAllAlong", ShootingTest::Flags)
bool FPushStunPoseTest::RunTest(const FString& Parameters)
{
	using namespace RockedEnemies;
	TArray<const TCHAR*> Types = EnemyTypesTestContent::GetTypeNames();
	Types.Add(EnemyTypesTestContent::Enforcer);
	for (const TCHAR* Type : Types)
	{
		const TRocked<AEnemyCharacter> Both(Type, TEXT("root"), FVector::ZeroVector, 0.f);
		for (AEnemyCharacter* Enemy : {Both.Hit, Both.Still})
		{
			EnemiesTest::Shoot(*Enemy, FVector::BackwardVector, 0.05f * Enemy->GetHealth()->GetMaxHealth());
		}
		PushTest::Stun(*Both.Hit);
		const float Duration = Both.Hit->GetPushable()->Settings.StunDuration;
		FString Seen;
		const double Least = PushStunPoseTest::LeastBent(Both, 0.5f, Duration, Seen);
		AddInfo(FString::Printf(TEXT("%s, cm every quarter of a second:%s"), Type, *Seen));
		TestTrue(FString::Printf(TEXT("%s: bent all along (least %.1f cm)"), Type, Least), Least > 4.0);
		Both.F.Tick(3.f);
		const FString Clip = PlayingClip(*Both.Hit);
		TestEqual(FString::Printf(TEXT("%s: plays what the other one plays"), Type), Clip, PlayingClip(*Both.Still));
		// Bodies with a clip of their own for a stagger came back to the idle clip later than the other one: they are out of step.
		if (!PushStunPoseTest::StaggersByClip(Type))
		{
			const double After = PushStunPoseTest::Bent(*Both.Hit, *Both.Still);
			TestTrue(FString::Printf(TEXT("%s: stands again (%.1f cm)"), Type, After), After < 4.0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushStunPoseLateTest, "TypicalShooter.Push.Stun.BendsBackFromALateStagger", ShootingTest::Flags)
bool FPushStunPoseLateTest::RunTest(const FString& Parameters)
{
	for (const TCHAR* Type : PushStunPoseTest::ClipTypes)
	{
		const RockedEnemies::TRocked<AEnemyCharacter> Both(Type, TEXT("root"), FVector::ZeroVector, 0.f);
		// The stagger is over, its clip still plays its way back to rest.
		Both.Hit->GetStagger()->Stagger(0.8f);
		Both.F.Tick(1.f);
		PushTest::Stun(*Both.Hit);
		FString Seen;
		const double Least = PushStunPoseTest::LeastBent(Both, 1.25f, Both.Hit->GetPushable()->Settings.StunDuration, Seen);
		AddInfo(FString::Printf(TEXT("%s, cm every quarter of a second:%s"), Type, *Seen));
		TestTrue(FString::Printf(TEXT("%s: bent all along (least %.1f cm)"), Type, Least), Least > 20.0);
	}
	return true;
}

#endif
