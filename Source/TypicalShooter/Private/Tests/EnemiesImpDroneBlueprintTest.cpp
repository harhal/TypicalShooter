// The imp drone as authored (NeoPlasma R9): killed, its body goes limp without the ball it carried, and the core lies on the floor
// after the body has gone. Its cage is as big as the common core and opens to take one in and to put it out (R1, R17).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Materials/Material.h"
#include "Tests/EnemyBodyBlueprint.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace EnemiesImpDroneBlueprintTest
{
	/** The ball in its cage: the only static part with the plasma material of the loose core. */
	UStaticMeshComponent* FindOrb(const AEnemyCharacter& Drone)
	{
		const UMaterial* Plasma = NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->GetBall()->GetMaterial(0)->GetBaseMaterial();
		TInlineComponentArray<UStaticMeshComponent*> Parts(&Drone);
		UStaticMeshComponent** Orb = Parts.FindByPredicate([Plasma](const UStaticMeshComponent* Part)
		{
			UMaterialInterface* Material = Part->GetMaterial(0);
			return Material && Material->GetBaseMaterial() == Plasma;
		});
		return Orb ? *Orb : nullptr;
	}

	const TCHAR* const TakeCore = TEXT("/Game/Enemies/Animations/Common/Common/Common/A_Arachnomant_TakeCore");
	const TCHAR* const PutCore = TEXT("/Game/Enemies/Animations/Common/Common/Common/A_Arachnomant_PutCore");

	/** Where the ball is from its place in the cage and how far the jaws under it are open, degrees, at Time of the clip. */
	struct FCageState
	{
		double CoreAway = 0.0;
		double JawAngle = 0.0;
	};

	FCageState Pose(const AEnemyCharacter& Drone, const UStaticMeshComponent& Orb, UAnimSequence& Clip, float Time)
	{
		USkeletalMeshComponent* Mesh = Drone.GetMesh();
		Mesh->PlayAnimation(&Clip, false);
		Mesh->SetPosition(Time, false);
		Mesh->TickAnimation(0.f, false);
		Mesh->RefreshBoneTransforms();
		Mesh->UpdateChildTransforms();
		const FReferenceSkeleton& Bones = Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
		const auto FromRest = [&](const TCHAR* Bone)
		{
			const FTransform Now = Mesh->GetSocketTransform(Bone, RTS_ParentBoneSpace);
			return Now.GetRelativeTransform(Bones.GetRefBonePose()[Bones.FindBoneIndex(Bone)]);
		};
		FCageState State;
		State.CoreAway = FVector::Dist(Orb.Bounds.Origin, Mesh->GetBoneLocation(TEXT("body")));
		State.JawAngle = FMath::RadiansToDegrees(FMath::Min(FromRest(TEXT("cage_front")).GetRotation().GetAngle(), FromRest(TEXT("cage_back")).GetRotation().GetAngle()));
		return State;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesImpDroneBodyCageTest, "TypicalShooter.Enemies.ImpDrone.Body.CageLetsTheCoreThrough", ShootingTest::Flags)
bool FEnemiesImpDroneBodyCageTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesImpDroneBlueprintTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Drone = EnemyBodyBlueprint::Spawn(F, EnemyTypesTestContent::ImpDrone);
	F.Tick(0.1f);
	const UStaticMeshComponent* Orb = FindOrb(*Drone);
	const UStaticMeshComponent* Ball = NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->GetBall();
	UAnimSequence* Clips[] = {LoadObject<UAnimSequence>(nullptr, TakeCore), LoadObject<UAnimSequence>(nullptr, PutCore)};
	if (!TestNotNull(TEXT("The ball in the cage"), Orb) || !TestNotNull(TEXT("Clip: takes a core in"), Clips[0]) || !TestNotNull(TEXT("Clip: puts it out"), Clips[1]))
	{
		return false;
	}
	const double Radius = Ball->GetStaticMesh()->GetBoundingBox().GetExtent().Z * Ball->GetRelativeScale3D().Z;
	TestEqual(TEXT("It carries the core everyone has"), Orb->GetStaticMesh()->GetBoundingBox().GetExtent().Z * Orb->GetComponentScale().Z, Radius, 0.5);
	for (UAnimSequence* Clip : Clips)
	{
		const bool bTakes = Clip == Clips[0];
		const float Length = Clip->GetPlayLength();
		const FCageState In = Pose(*Drone, *Orb, *Clip, bTakes ? Length : 0.f);
		const FCageState Out = Pose(*Drone, *Orb, *Clip, bTakes ? 0.f : Length);
		TestTrue(*FString::Printf(TEXT("%s: the core sits in the shut cage (%.1f cm, %.0f deg)"), *Clip->GetName(), In.CoreAway, In.JawAngle), In.CoreAway < 2.0 && In.JawAngle < 2.0);
		TestTrue(*FString::Printf(TEXT("%s: the core is clear of it (%.1f cm)"), *Clip->GetName(), Out.CoreAway), Out.CoreAway > Radius * 2.0);
		constexpr int32 Steps = 60;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const FCageState Now = Pose(*Drone, *Orb, *Clip, Length * Step / Steps);
			if (Now.CoreAway > 2.0 && Now.CoreAway < Radius * 1.5 && Now.JawAngle < 45.0)
			{
				AddError(FString::Printf(TEXT("%s, step %d: the core goes through a shut cage (%.1f cm, %.0f deg)"), *Clip->GetName(), Step, Now.CoreAway, Now.JawAngle));
				break;
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesImpDroneBodyDropsCoreTest, "TypicalShooter.Enemies.ImpDrone.Body.DropsItsCore", ShootingTest::Flags)
bool FEnemiesImpDroneBodyDropsCoreTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Drone = EnemyBodyBlueprint::Spawn(F, EnemyTypesTestContent::ImpDrone);
	Drone->SetActorLocation(FVector(0.0, 0.0, 200.0));
	F.Tick(0.2f);
	const UStaticMeshComponent* Orb = EnemiesImpDroneBlueprintTest::FindOrb(*Drone);
	if (!TestTrue(TEXT("Alive: the ball is in its cage"), Orb && Orb->IsVisible()))
	{
		return false;
	}
	EnemiesTest::Hit(Drone, 1000.f);
	TestFalse(TEXT("Killed: the cage is empty"), Orb->IsVisible());
	const TArray<ANeoPlasmaCore*> Cores = NeoPlasmaTest::FindAll<ANeoPlasmaCore>(F);
	if (!TestEqual(TEXT("... the core is out"), Cores.Num(), 1))
	{
		return false;
	}
	const TWeakObjectPtr<ANeoPlasmaCore> Core = Cores[0];
	const TWeakObjectPtr<AEnemyCharacter> Body = Drone;
	F.Tick(1.f);
	TestTrue(TEXT("The body fell to the floor and breaks down there"), Body.IsValid() && Body->GetDeath()->IsDown() && Body->GetMesh()->GetBoneLocation(TEXT("body")).Z < 100.0);
	F.Tick(Body.IsValid() ? Body->DeathLifeSpan : 0.f);
	TestFalse(TEXT("The body goes away"), Body.IsValid());
	TestTrue(TEXT("The core lies on the floor"), Core.IsValid() && Core->GetActorLocation().Z > 0.0 && Core->GetActorLocation().Z < 60.0);
	return true;
}

#endif
