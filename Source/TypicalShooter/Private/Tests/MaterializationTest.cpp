// The materialization circle on a bare actor (Docs/Features/Materialization.md R2, R7, R11, R12): its passes, what it tells, the end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Materialization/MaterializationSettings.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestMaterializationListener.h"
#include "UObject/StrongObjectPtr.h"

namespace MaterializationTest
{
	using EPass = EMaterializationPass;

	struct FBareScene
	{
		ShootingTest::FWorldFixture F{true};
		TStrongObjectPtr<UTestMaterializationListener> Heard{NewObject<UTestMaterializationListener>()};
		const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();

		template <class T = UMaterializationComponent>
		T* Spawn() const
		{
			return F.SpawnWithComponent<T>([this](T& Circle) { Heard->Listen(Circle); });
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationPassesTest, "TypicalShooter.Materialization.AppearsAndVanishes", ShootingTest::Flags)
bool FMaterializationPassesTest::RunTest(const FString& Parameters)
{
	using namespace MaterializationTest;
	const FBareScene S;
	TestTrue(TEXT("The circle is drawn, rises and goes out"), S.Times.DrawTime > 0.f && S.Times.RiseTime > 0.f && S.Times.FadeTime > 0.f);
	UMaterializationComponent* Circle = S.Spawn();
	TestTrue(TEXT("Nothing by itself"), Circle->GetPass() == EPass::None);

	TestTrue(TEXT("It appears"), Circle->Appear());
	TestTrue(TEXT("It is appearing"), Circle->GetPass() == EPass::Appear);
	TestFalse(TEXT("Not twice at once"), Circle->Appear());
	TestFalse(TEXT("It does not vanish before it is there"), Circle->Vanish());
	S.F.Tick(S.Times.GetBodyTime() - 0.1f);
	TestTrue(TEXT("The circle still rises"), Circle->GetPass() == EPass::Appear);
	S.F.Tick(0.2f);
	TestTrue(TEXT("The body is whole"), Circle->GetPass() == EPass::None);
	TestTrue(TEXT("Told once that it started"), S.Heard->Started == TArray<EPass>{EPass::Appear});
	TestTrue(TEXT("Told once that it is whole"), S.Heard->Done == TArray<EPass>{EPass::Appear});
	S.F.Tick(S.Times.GetPassTime());

	const TWeakObjectPtr<AActor> Actor = Circle->GetOwner();
	TestTrue(TEXT("It vanishes"), Circle->Vanish());
	TestFalse(TEXT("Vanishing once is enough"), Circle->Vanish());
	S.F.Tick(S.Times.GetBodyTime() + 0.1f);
	TestTrue(TEXT("The circle goes out before the actor goes"), Actor.IsValid() && !Actor->IsActorBeingDestroyed());
	TestTrue(TEXT("Told that the body is gone"), S.Heard->Done == TArray<EPass>({EPass::Appear, EPass::Vanish}));
	S.F.Tick(S.Times.FadeTime + 0.1f);
	TestFalse(TEXT("The actor is destroyed"), Actor.IsValid() && !Actor->IsActorBeingDestroyed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationStaysTest, "TypicalShooter.Materialization.WhoMayNotVanishStays", ShootingTest::Flags)
bool FMaterializationStaysTest::RunTest(const FString& Parameters)
{
	using namespace MaterializationTest;
	const FBareScene S;
	UMaterializationComponent* Circle = S.Spawn<UTestStayingMaterialization>();
	TestFalse(TEXT("It may not vanish"), Circle->Vanish());
	S.F.Tick(S.Times.GetPassTime() + 0.1f);
	TestTrue(TEXT("Nothing was told"), S.Heard->Started.IsEmpty() && S.Heard->Done.IsEmpty());
	TestFalse(TEXT("It is still there"), Circle->GetOwner()->IsActorBeingDestroyed());
	TestTrue(TEXT("It can appear all the same"), Circle->Appear());
	return true;
}

#endif
