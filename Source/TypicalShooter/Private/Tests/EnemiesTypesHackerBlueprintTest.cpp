// Tests for the hacker's body in BP_Enemy_Hacker, the DM-HK Infiltrator (Docs/Features/HackerBody.md R1-R3, R5, R6, R8, R9, R12):
// on the mannequin's skeleton, the laptop's case and lid are meshes of their own that ride the free bones the clips drive,
// colliders on the body only - and one zone, the head, that follows its bone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/StaticMesh.h"
#include "Tests/EnemyBodyBlueprint.h"

namespace EnemiesTypesHackerBlueprintTest
{
	/** The laptop's part that rides Bone, if any. */
	const UStaticMeshComponent* PartOn(const AEnemyCharacter& Enemy, const FName Bone)
	{
		TInlineComponentArray<UStaticMeshComponent*> Parts(&Enemy);
		UStaticMeshComponent* const* Found = Parts.FindByPredicate([&Enemy, Bone](const UStaticMeshComponent* Part)
		{
			return Part->GetAttachParent() == Enemy.GetMesh() && Part->GetAttachSocketName() == Bone && Part->GetStaticMesh();
		});
		return Found ? *Found : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBlueprintPartsTest, "TypicalShooter.Enemies.Types.HackerBody.Parts", ShootingTest::Flags)
bool FEnemiesTypesHackerBlueprintPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyHacker* Hacker = Cast<AEnemyHacker>(Spawn(F, EnemyTypesTestContent::Hacker));
	const USkeletalMeshComponent* Mesh = Hacker->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TestParts(*this, *Hacker, 0);
	for (const TCHAR* Bone : {TEXT("interaction"), TEXT("center_of_mass")})
	{
		const UStaticMeshComponent* Part = EnemiesTypesHackerBlueprintTest::PartOn(*Hacker, Bone);
		if (TestNotNull(FString::Printf(TEXT("A part of the laptop on %s"), Bone), Part))
		{
			TestEqual(Part->GetName() + TEXT(" takes no shots"), Part->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
			TestTrue(Part->GetName() + TEXT(" lies on the bone as the clips have it"), Part->GetRelativeTransform().Equals(FTransform::Identity));
		}
	}
	TestColliders(*this, *Hacker,
		{TEXT("head"), TEXT("spine_02"), TEXT("spine_04"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_r"), TEXT("thigh_r"), TEXT("calf_l")},
		{TEXT("interaction"), TEXT("center_of_mass")});
	const double Head = Mesh->GetBoneLocation(TEXT("head")).Z - Mesh->GetBoneLocation(TEXT("root")).Z;
	TestTrue(FString::Printf(TEXT("As tall as the mannequin (the head bone at %.0f cm)"), Head), Head > 150.0 && Head < 175.0);
	TestTrue(TEXT("Keeps its own textures (not tinted)"), !Hacker->GetLook()->bTintBodyMesh);
	const float Hue = EnemyLooks::Hue(Hacker->GetLook()->Look.Accent);
	TestTrue(FString::Printf(TEXT("Acid violet, between blue and pink (hue %.0f)"), Hue), Hue > 250.f && Hue < 290.f);
	TestEqual(TEXT("Its beam is a tube the signs wind around"), Hacker->GetBeam()->Shape, EEnemyLookShape::Cylinder);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBlueprintHeadTest, "TypicalShooter.Enemies.Types.HackerBody.HeadIsTheWeakSpot", ShootingTest::Flags)
bool FEnemiesTypesHackerBlueprintHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const TCHAR* Type = EnemyTypesTestContent::Hacker;
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemyCharacter* Hacker = Spawn(F, Type);
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Hacker);
		TestTrue(TEXT("One zone, the head"), Spots.Num() == 1 && Spots[0]->Kind == EEnemyWeakSpotKind::Head);
		TestEqual(TEXT("... on its bone"), Hacker->GetHeadWeakSpot()->GetAttachSocketName(), FName(TEXT("head")));
	}
	const auto HeadAnd = [Type](const FVector& Offset)
	{
		return LostToShotAt(Type, [&Offset](const AEnemyCharacter& Hacker) { return Hacker.GetHeadWeakSpot()->GetComponentLocation() + Offset; });
	};
	const float Chest = LostToShotAtBone(Type, TEXT("spine_04"));
	const float Head = HeadAnd(FVector::ZeroVector);
	TestTrue(FString::Printf(TEXT("A shot at the chest wounds (%.1f)"), Chest), Chest > 0.f);
	TestTrue(FString::Printf(TEXT("... at the head harder (%.1f)"), Head), Head > Chest);
	TestEqual(TEXT("The horns stop no shots"), HeadAnd(FVector(0.0, 24.0, 22.0)), 0.f);
	return true;
}

#endif
