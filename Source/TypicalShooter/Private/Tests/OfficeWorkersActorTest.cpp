// The office worker in a bare ticking world: it wears its look (OfficeWorkers R3, R9, R10) and stops what a cover stops (R18, R19).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Tests/OfficeWorkersTestActor.h"
#include "Tests/OfficeWorkersTestKit.h"
#include "Tests/ShootingTestFixture.h"
#include "Tests/TestShooting.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersActorPartsTest, "TypicalShooter.OfficeWorkers.Actor.Parts", OfficeWorkersTest::Flags)
bool FOfficeWorkersActorPartsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const UOfficeWorkerKit* Kit = OfficeWorkersTest::LoadKit();
	if (!TestNotNull(TEXT("The blueprint has a kit"), Kit))
	{
		return false;
	}
	const AOfficeWorker* Worker = OfficeWorkersTest::Spawn(*F.World, FVector::ZeroVector, {{EOfficeWorkerSlot::Body, TEXT("M1")}, {EOfficeWorkerSlot::Hair, TEXT("U_H1")},
		{EOfficeWorkerSlot::Beard, NAME_None}, {EOfficeWorkerSlot::Glasses, TEXT("G1")}, {EOfficeWorkerSlot::Accessory, TEXT("A1")},
		{EOfficeWorkerSlot::JawImplant, TEXT("J1")}, {EOfficeWorkerSlot::ArmImplant, TEXT("R2")}});
	const FOfficeWorkerLook& Look = Worker->GetLook();
	TestTrue(TEXT("Dressed when it begins to play"), Look.IsPicked());
	const USkeletalMeshComponent* Body = Worker->GetPartMesh(EOfficeWorkerSlot::Body);
	for (const EOfficeWorkerSlot Slot : OfficeWorkersTest::Slots)
	{
		const USkeletalMeshComponent* Mesh = Worker->GetPartMesh(Slot);
		const FOfficeWorkerPart* Part = Kit->FindPart(Slot, Look.GetPart(Slot));
		const FString Name = Look.GetPart(Slot).ToString();
		TestTrue(Name + TEXT(": the mesh of the look"), Mesh->GetSkeletalMeshAsset() == (Part ? Part->Mesh.Get() : nullptr));
		if (Part && Mesh != Body)
		{
			TestTrue(Name + TEXT(": follows the pose of the body"), Mesh->LeaderPoseComponent.Get() == Body);
			TestEqual(Name + TEXT(": fits the head"), Mesh->GetMorphTarget(Kit->FindBody(TEXT("M1"))->MorphOfOthers), 1.f);
		}
	}
	const FName UnderHat = Kit->FindPart(EOfficeWorkerSlot::Accessory, TEXT("A1"))->MorphOfOthers;
	TestEqual(TEXT("The hair lies under the hat"), Worker->GetPartMesh(EOfficeWorkerSlot::Hair)->GetMorphTarget(UnderHat), 1.f);

	TestFalse(TEXT("It has a neck implant"), Look.GetPart(EOfficeWorkerSlot::NeckImplant).IsNone());
	TestEqual(TEXT("The sleeve is rolled up over the forearm"), Body->GetMorphTarget(Kit->FindPart(EOfficeWorkerSlot::ArmImplant, TEXT("R2"))->MorphOfOthers), 1.f);

	const FOfficeWorkerComplexion* Complexion = Kit->FindComplexionOf(Look.Body);
	if (!TestNotNull(TEXT("The body has a complexion"), Complexion))
	{
		return false;
	}
	const FName HairParameter = Kit->ColorParameters.Hair;
	const auto ColorOf = [Worker](EOfficeWorkerSlot Slot, int32 Index, FName Parameter)
	{
		FLinearColor Color = FLinearColor::Transparent;
		const UMaterialInterface* Material = Worker->GetPartMesh(Slot)->GetMaterial(Index);
		return Material && Material->GetVectorParameterValue(Parameter, Color) ? Color : FLinearColor::Transparent;
	};
	TestEqual(TEXT("The hair has its colour"), ColorOf(EOfficeWorkerSlot::Hair, 0, HairParameter), Complexion->HairColors[Look.HairColor]);
	TestEqual(TEXT("... the brows too"), ColorOf(EOfficeWorkerSlot::Body, 1, HairParameter), Complexion->HairColors[Look.HairColor]);
	TestEqual(TEXT("The skin has its tone"), ColorOf(EOfficeWorkerSlot::Body, 0, Kit->ColorParameters.Skin), Complexion->SkinTones[Look.SkinTone]);
	TestEqual(TEXT("The shirt has its shade"), ColorOf(EOfficeWorkerSlot::Body, 0, Kit->ColorParameters.Shirt), Kit->Clothes[Look.Clothes].Shirt);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersActorNeckGlowsTest, "TypicalShooter.OfficeWorkers.Actor.NeckGlows", OfficeWorkersTest::Flags)
bool FOfficeWorkersActorNeckGlowsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AOfficeWorker* Worker = OfficeWorkersTest::Spawn(*F.World, FVector::ZeroVector);
	if (!TestNotNull(TEXT("A worker with a kit"), Worker ? Worker->GetKit() : nullptr))
	{
		return false;
	}
	const float Glow = Worker->GetKit()->Neck.Glow;
	TestEqual(TEXT("Matt at first"), OfficeWorkersTest::NeckGlow(*Worker), 0.f);
	Worker->SetNeckGlowing(true);
	TestEqual(TEXT("Glows as the kit says"), OfficeWorkersTest::NeckGlow(*Worker), Glow);
	Worker->PickLook(2);
	TestEqual(TEXT("... in a new look too"), OfficeWorkersTest::NeckGlow(*Worker), Glow);
	Worker->SetNeckGlowing(false);
	TestEqual(TEXT("Matt again"), OfficeWorkersTest::NeckGlow(*Worker), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOfficeWorkersActorStopsShotsTest, "TypicalShooter.OfficeWorkers.Actor.StopsShots", OfficeWorkersTest::Flags)
bool FOfficeWorkersActorStopsShotsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AOfficeWorker* Worker = OfficeWorkersTest::Spawn(*F.World, FVector(300.f, 0.f, 0.f));
	ATargetDummy* Behind = F.World->SpawnActor<ATestDummy>(FVector(600.f, 0.f, 0.f), FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("A worker"), Worker))
	{
		return false;
	}
	FProjectileShotParams Params = TestShooting::ShotParams();
	Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10.f);
	AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform::Identity, Params);
	F.Tick(0.3f);
	TestEqual(TEXT("The shot does not reach who stands behind"), Behind->GetHealth(), Behind->MaxHealth);
	TestFalse(TEXT("It has no health: nothing to hit"), Worker->Implements<UShotDamageReceiver>());

	const FVector From = FVector::ZeroVector;
	const FVector To(550.f, 0.f, 0.f);
	TestTrue(TEXT("Enemies do not see through it"), F.World->LineTraceTestByChannel(From, To, ECC_Visibility));
	const FCollisionShape Player = FCollisionShape::MakeCapsule(30.f, 80.f);
	TestTrue(TEXT("Nobody walks through it"), F.World->SweepTestByChannel(From, To, FQuat::Identity, ECC_Pawn, Player));
	TestTrue(TEXT("Enemies walk around it"), Worker->GetRootComponent()->CanEverAffectNavigation());

	Worker->Destroy();
	AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform::Identity, Params);
	F.Tick(0.3f);
	TestTrue(TEXT("Without the worker the same shot hits"), Behind->GetHealth() < Behind->MaxHealth);
	return true;
}

#endif
