// Tests for the scavenger's body in BP_Enemy_Scavenger, the DM-PR (Docs/Features/ScavengerBody.md): on a skeleton of its own, the
// glass of the tank and the lamp are meshes of their own, colliders on the body only; the tank has four empty cells to fill; one
// zone, the head, that follows its bone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyScavenger.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Tests/EnemyBodyBlueprint.h"

namespace EnemiesScavengerBlueprintTest
{
	/** What lies in the glass: parts on the tank's bone. */
	TArray<const UStaticMeshComponent*> TankCells(const AEnemyCharacter& Robot)
	{
		TArray<const UStaticMeshComponent*> Cells;
		for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(&Robot))
		{
			if (Part->GetAttachParent() == Robot.GetMesh() && Part->GetAttachSocketName() == FName(TEXT("tank")))
			{
				Cells.Add(Part);
			}
		}
		return Cells;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerBodyTest, "TypicalShooter.Enemies.Types.Scavenger.Body", ShootingTest::Flags)
bool FEnemiesScavengerBodyTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Robot = Spawn(F, EnemyTypesTestContent::Scavenger);
	const USkeletalMeshComponent* Mesh = Robot->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TestParts(*this, *Robot, 2);
	TestColliders(*this, *Robot,
		{TEXT("head"), TEXT("cheek_l"), TEXT("cheek_r"), TEXT("spine_01"), TEXT("tank"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_r"),
			TEXT("hand_l"), TEXT("thigh_r"), TEXT("calf_l"), TEXT("foot_r")},
		{TEXT("lamp"), TEXT("roller_l"), TEXT("grinder_up"), TEXT("heel_f_r")});
	TestFalse(TEXT("Keeps its own textures (not tinted)"), Robot->GetLook()->bTintBodyMesh);

	const FBox Box = Mesh->GetSkeletalMeshAsset()->GetBounds().TransformBy(Mesh->GetComponentTransform()).GetBox();
	const TArray<const UStaticMeshComponent*> Cells = EnemiesScavengerBlueprintTest::TankCells(*Robot);
	TestEqual(TEXT("The tank has four cells"), Cells.Num(), 4);
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		TestNull(TEXT("... empty at first"), Cells[Index]->GetStaticMesh().Get());
		TestEqual(TEXT("... that take no shots"), Cells[Index]->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
		TestTrue(TEXT("... on its back"), FMath::Abs(Cells[Index]->GetComponentLocation().Y) < 3.0 && Box.IsInside(Cells[Index]->GetComponentLocation())
			&& Cells[Index]->GetComponentLocation().Z > Mesh->GetBoneLocation(TEXT("spine_01")).Z);
		TestTrue(TEXT("... each in a place of its own"), Index == 0
			|| FVector::Dist(Cells[Index]->GetComponentLocation(), Cells[Index - 1]->GetComponentLocation()) > 5.0);
	}

	// The reference pose: what the capsule has to hold.
	const UCapsuleComponent* Capsule = Robot->GetCapsuleComponent();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float Centre = Capsule->GetComponentLocation().Z;
	TestTrue(FString::Printf(TEXT("Stands on the capsule's bottom (%.1f vs %.1f)"), Box.Min.Z, Centre - HalfHeight), FMath::Abs(Box.Min.Z - Centre + HalfHeight) <= 3.0);
	TestTrue(FString::Printf(TEXT("The capsule holds its height (%.1f vs %.1f)"), Box.Max.Z, Centre + HalfHeight), Box.Max.Z <= Centre + HalfHeight + 6.0);
	const FVector Size = Box.GetSize();
	TestTrue(FString::Printf(TEXT("Long and low, its head in front (%s)"), *Size.ToString()), Size.X > 1.5 * Size.Y && Size.X > Size.Z
		&& Mesh->GetBoneLocation(TEXT("head")).X > Mesh->GetBoneLocation(TEXT("pelvis")).X + 30.0);
	TestTrue(FString::Printf(TEXT("Centred on the capsule (%.1f)"), Box.GetCenter().X), FMath::Abs(Box.GetCenter().X - Robot->GetActorLocation().X) <= 10.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerLightsTest, "TypicalShooter.Enemies.Types.Scavenger.LightsTellItsMood", ShootingTest::Flags)
bool FEnemiesScavengerLightsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyScavenger* Robot = CastChecked<AEnemyScavenger>(EnemyBodyBlueprint::Spawn(F, EnemyTypesTestContent::Scavenger));
	const auto GetGlow = [Robot]
	{
		float Glow = 0.f;
		Robot->GetMesh()->GetMaterial(0)->GetScalarParameterValue(FName(TEXT("EmissiveStrength")), Glow);
		return Glow;
	};
	const FName Brow(TEXT("Core"));
	const float Working = GetGlow();
	TestFalse(TEXT("Peaceful from the start: its brow is dark"), Robot->GetLook()->IsGroupVisible(Brow));

	Robot->FindComponentByClass<UServiceRobotAlertComponent>()->GetAttackingChangedDelegate().Broadcast(true);
	TestTrue(TEXT("Attacking: the brow burns"), Robot->GetLook()->IsGroupVisible(Brow));
	TestTrue(FString::Printf(TEXT("... and the body glows far brighter (%.2f vs %.2f)"), GetGlow(), Working), GetGlow() > 10.f * Working);

	Robot->FindComponentByClass<UServiceRobotAlertComponent>()->GetAttackingChangedDelegate().Broadcast(false);
	TestFalse(TEXT("Back to work: the brow is dark"), Robot->GetLook()->IsGroupVisible(Brow));
	TestEqual(TEXT("... and the body dim"), GetGlow(), Working);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesScavengerHeadTest, "TypicalShooter.Enemies.Types.Scavenger.HeadIsTheWeakSpot", ShootingTest::Flags)
bool FEnemiesScavengerHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const TCHAR* Type = EnemyTypesTestContent::Scavenger;
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemyCharacter* Robot = Spawn(F, Type);
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Robot);
		TestTrue(TEXT("One zone, the head"), Spots.Num() == 1 && Spots[0]->Kind == EEnemyWeakSpotKind::Head);
		TestEqual(TEXT("... on its bone"), Robot->GetHeadWeakSpot()->GetAttachSocketName(), FName(TEXT("head")));
	}
	const float Leg = LostToShotAtBone(Type, TEXT("lowerarm_l"));
	const float Head = LostToShotAt(Type, [](const AEnemyCharacter& Robot) { return Robot.GetHeadWeakSpot()->GetComponentLocation(); });
	TestTrue(FString::Printf(TEXT("A shot at a leg wounds (%.1f)"), Leg), Leg > 0.f);
	TestTrue(FString::Printf(TEXT("... at the head harder (%.1f)"), Head), Head > Leg);
	return true;
}

#endif
