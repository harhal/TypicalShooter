// A moved office worker walks, a standing one goes back to what they did (OfficeWorkers R15), with the real blueprint.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "OfficeWorkers/OfficeWorkerAnimInstance.h"
#include "Tests/OfficeWorkersTestActor.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersWalkTest, "TypicalShooter.OfficeWorkers.Animation.WalksWhenMoved", ShootingTest::Flags)
bool FOfficeWorkersWalkTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AOfficeWorker* Worker = OfficeWorkersTest::Spawn(*F.World, FVector(0.0, 0.0, 100.0), {{EOfficeWorkerSlot::Body, TEXT("M1")}});
	const UOfficeWorkerAnimInstance* Anim = Worker ? Cast<UOfficeWorkerAnimInstance>(Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetAnimInstance()) : nullptr;
	if (!TestNotNull(TEXT("The body has its animation blueprint"), Anim))
	{
		return false;
	}
	F.Tick(0.2f);
	TestFalse(TEXT("Stands"), Anim->IsWalking());
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Worker->AddActorWorldOffset(FVector(2.5, 0.0, 0.0));
		F.Tick(1.f / 60.f);
	}
	TestTrue(TEXT("Walks while somebody moves them"), Anim->IsWalking());
	F.Tick(1.f);
	TestFalse(TEXT("Stopped: stands again"), Anim->IsWalking());
	return true;
}

#endif
