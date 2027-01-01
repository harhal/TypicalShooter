// An office worker can go through the materialization circle (Docs/Features/Materialization.md R20): every part of every look is made
// of materials that can be cut. The worker itself has no such component yet, the test gives it one.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/SkeletalMesh.h"
#include "Materialization/MaterializationComponent.h"
#include "Tests/MaterializationLook.h"
#include "Tests/OfficeWorkersTestActor.h"
#include "Tests/OfficeWorkersTestKit.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationOfficeWorkersTest, "TypicalShooter.Materialization.OfficeWorkersComeAndGo", ShootingTest::Flags)
bool FMaterializationOfficeWorkersTest::RunTest(const FString& Parameters)
{
	using namespace MaterializationLook;
	const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();
	const ShootingTest::FWorldFixture F(true);
	for (int32 Seed = 1; Seed <= 12; ++Seed)
	{
		AOfficeWorker* Worker = OfficeWorkersTest::Spawn(*F.World, FVector(200.0 * Seed, 0.0, 0.0), {}, Seed);
		UMaterializationComponent* Circle = NewObject<UMaterializationComponent>(Worker);
		Circle->RegisterComponent();
		for (const UMeshComponent* Part : FindParts(*Worker))
		{
			for (const UMaterialInterface* Material : Part->GetMaterials())
			{
				TestTrue(FString::Printf(TEXT("%s of %s can be cut"), *GetNameSafe(Material), *Part->GetName()),
					Material && ReadScalar(*Material, TEXT("MaterializeCell")) > 0.f && Material->GetBlendMode() != BLEND_Opaque);
			}
		}
		const int32 Parts = FindParts(*Worker).Num();
		TestTrue(TEXT("It has parts"), Parts > 1);
		TestTrue(TEXT("It appears"), Circle->Appear());
		F.Tick(0.5f * Times.DrawTime);
		TestEqual(TEXT("Nothing of it is switched off: all of it is cut"), FindParts(*Worker).Num(), Parts);
		TestEqual(TEXT("A hologram"), ReadScalar(*Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetMaterial(0), TEXT("MaterializeHologram")), 1.f);
		F.Tick(Times.GetPassTime());
		TestEqual(TEXT("In its own colours"), ReadScalar(*Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetMaterial(0), TEXT("MaterializeCut")), 0.f);
		const TWeakObjectPtr<AOfficeWorker> Gone = Worker;
		TestTrue(TEXT("It vanishes"), Circle->Vanish());
		F.Tick(Times.GetPassTime() + 0.1f);
		TestFalse(TEXT("It is removed"), Gone.IsValid());
	}
	return true;
}

#endif
