// Tests for the cyber dog's body in BP_Enemy_CyberDog, the DM-DH Robo Hound (Docs/Features/RoboHoundBody.md R2-R5, R10, R11): on a
// skeleton of its own, the module on its back is a mesh of its own on its bone, colliders on the body only; one zone, the head,
// that follows its bone; killed, it falls as a ragdoll and goes dark with the module on its back.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Tests/EnemyBodyBlueprint.h"

namespace EnemiesCyberDogBlueprintTest
{
	const FName ModuleBone(TEXT("module"));

	const UStaticMeshComponent* Module(const AEnemyCharacter& Dog)
	{
		TInlineComponentArray<UStaticMeshComponent*> Parts(&Dog);
		UStaticMeshComponent* const* Found = Parts.FindByPredicate([&Dog](const UStaticMeshComponent* Part)
		{
			return Part->GetAttachParent() == Dog.GetMesh() && Part->GetAttachSocketName() == ModuleBone && Part->GetStaticMesh();
		});
		return Found ? *Found : nullptr;
	}

	float Glow(const UMeshComponent& Part)
	{
		float Value = -1.f;
		Part.GetMaterial(0)->GetScalarParameterValue(FName(TEXT("EmissiveStrength")), Value);
		return Value;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogBodyTest, "TypicalShooter.Enemies.Types.CyberDog.Body", ShootingTest::Flags)
bool FEnemiesCyberDogBodyTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Dog = Spawn(F, EnemyTypesTestContent::CyberDog);
	const USkeletalMeshComponent* Mesh = Dog->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TestParts(*this, *Dog, 0);
	TestColliders(*this, *Dog,
		{TEXT("head"), TEXT("neck_01"), TEXT("spine_02"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_r"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("paw_b_l")},
		{TEXT("ear_l"), TEXT("tail_02"), TEXT("flap_01_r"), TEXT("module")});
	TestFalse(TEXT("Keeps its own textures (not tinted)"), Dog->GetLook()->bTintBodyMesh);

	const UStaticMeshComponent* Module = EnemiesCyberDogBlueprintTest::Module(*Dog);
	if (TestNotNull(TEXT("The module is a mesh of its own on its bone"), Module))
	{
		TestEqual(TEXT("... takes no shots"), Module->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		TestEqual(TEXT("... 4 LODs"), Module->GetStaticMesh()->GetNumLODs(), 4);
		TestTrue(TEXT("... upright on the back"), Module->GetUpVector().Z > 0.95 && FMath::Abs(Module->GetComponentLocation().Y) < 3.0);
	}

	// The reference pose: what the capsule has to hold.
	const FBox Box = Mesh->GetSkeletalMeshAsset()->GetBounds().TransformBy(Mesh->GetComponentTransform()).GetBox();
	const UCapsuleComponent* Capsule = Dog->GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float Centre = Capsule->GetComponentLocation().Z;
	TestTrue(FString::Printf(TEXT("Stands on the capsule's bottom (%.1f vs %.1f)"), Box.Min.Z, Centre - HalfHeight), FMath::Abs(Box.Min.Z - Centre + HalfHeight) <= 3.0);
	TestTrue(FString::Printf(TEXT("Only the ears rise out of the capsule (%.1f vs %.1f)"), Mesh->GetBoneLocation(TEXT("head")).Z, Box.Max.Z),
		Mesh->GetBoneLocation(TEXT("head")).Z < Centre + HalfHeight - 5.0 && Box.Max.Z <= Centre + HalfHeight + 6.0);
	const FVector Size = Box.GetSize();
	TestTrue(FString::Printf(TEXT("Long and low, its head in front (%s)"), *Size.ToString()), Size.X > 1.5 * Size.Y && Size.X > Size.Z
		&& Mesh->GetBoneLocation(TEXT("head")).X > Mesh->GetBoneLocation(TEXT("pelvis")).X + 30.0);
	TestTrue(TEXT("Centred on the capsule"), FMath::Abs(Box.GetCenter().X - Dog->GetActorLocation().X) <= 10.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogHeadTest, "TypicalShooter.Enemies.Types.CyberDog.HeadIsTheWeakSpot", ShootingTest::Flags)
bool FEnemiesCyberDogHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const TCHAR* Type = EnemyTypesTestContent::CyberDog;
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemyCharacter* Dog = Spawn(F, Type);
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Dog);
		TestTrue(TEXT("One zone, the head"), Spots.Num() == 1 && Spots[0]->Kind == EEnemyWeakSpotKind::Head);
		TestEqual(TEXT("... on its bone"), Dog->GetHeadWeakSpot()->GetAttachSocketName(), FName(TEXT("head")));
	}
	const float Leg = LostToShotAtBone(Type, TEXT("lowerarm_l"));
	const float Head = LostToShotAt(Type, [](const AEnemyCharacter& Dog) { return Dog.GetHeadWeakSpot()->GetComponentLocation(); });
	TestTrue(FString::Printf(TEXT("A shot at a leg wounds (%.1f)"), Leg), Leg > 0.f);
	TestTrue(FString::Printf(TEXT("... at the head harder (%.1f)"), Head), Head > Leg);
	const float Ear = LostToShotAt(Type, [](const AEnemyCharacter& Dog)
	{
		return Dog.GetMesh()->GetSocketTransform(TEXT("ear_l")).GetLocation() + FVector(-6.0, 0.0, 10.0);
	});
	TestEqual(TEXT("The ears stop no shots"), Ear, 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogRagdollTest, "TypicalShooter.Enemies.Types.CyberDog.Ragdolls", ShootingTest::Flags)
bool FEnemiesCyberDogRagdollTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogBlueprintTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Dog = EnemyBodyBlueprint::Spawn(F, EnemyTypesTestContent::CyberDog);
	Dog->SetActorLocation(FVector(0.0, 0.0, 50.0));
	F.Tick(0.3f);
	const USkeletalMeshComponent* Mesh = Dog->GetMesh();
	const UStaticMeshComponent* Part = Module(*Dog);
	if (!TestNotNull(TEXT("The module"), Part))
	{
		return false;
	}
	TestTrue(TEXT("Alive: glows"), Glow(*Mesh) > 0.f && Glow(*Part) > 0.f);
	const double Standing = Mesh->GetBoneLocation(TEXT("spine_02")).Z;

	EnemiesTest::Hit(Dog, 1000.f);
	F.Tick(1.5f);
	TestTrue(TEXT("Falls as a ragdoll"), Dog->IsDead() && Dog->GetDeathRagdoll()->IsRagdolling());
	const double Lying = Mesh->GetBoneLocation(TEXT("spine_02")).Z;
	TestTrue(FString::Printf(TEXT("... down on the floor (%.0f, stood at %.0f cm)"), Lying, Standing), Lying < Standing - 15.0 && Lying > -5.0);
	double Farthest = 0.0;
	for (const TCHAR* Bone : {TEXT("head"), TEXT("paw_f_l"), TEXT("paw_b_r"), TEXT("pelvis")})
	{
		Farthest = FMath::Max(Farthest, FVector::Dist(Mesh->GetBoneLocation(Bone), Mesh->GetBoneLocation(TEXT("spine_02"))));
	}
	TestTrue(FString::Printf(TEXT("... in one piece (%.0f cm)"), Farthest), Farthest < 90.0);
	TestTrue(TEXT("The module stays on its back"), Part->GetAttachParent() == Mesh && Part->GetAttachSocketName() == ModuleBone);
	TestTrue(FString::Printf(TEXT("Goes dark (%.1f, %.1f)"), Glow(*Mesh), Glow(*Part)), Glow(*Mesh) == 0.f && Glow(*Part) == 0.f);
	const TWeakObjectPtr<AEnemyCharacter> Weak = Dog;
	F.Tick(Dog->DeathLifeSpan);
	TestFalse(TEXT("The body goes away"), Weak.IsValid());
	return true;
}

#endif
