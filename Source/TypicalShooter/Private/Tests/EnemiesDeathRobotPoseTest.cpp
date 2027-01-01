// A dying robot loses power: its drives fail one after another, it breaks down out of the pose its death caught it in
// (Docs/Features/DeathEffects.md R6), in the hand-edited blueprints.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesDeathPose.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesDeathRobotPoseTest
{
	/** The old pose gives way to the fall within this; s. */
	constexpr float Blend = 0.2f;
	/** Farther than this in one frame of the blend a limb did not jerk, it jumped; cm. */
	constexpr double Snap = 14.0;
	/** It sinks, no foot of it steps up while the old pose gives way; cm. */
	constexpr double Planted = 8.0;
	/** One leg has given way by then, and the robot is still up; s after death. */
	constexpr float Kneels = 0.45f;
	constexpr double Sunk = 0.85;
	constexpr double StillUp = 0.4;
	/** It lies by then, s after death; no higher than this, cm over the floor. */
	constexpr float Fallen = 1.25f;
	constexpr double Low = 45.0;
	/** No piece sits farther than this from the joint of its bone, cm. */
	constexpr double Inside = 36.0;

	/** The longest way from a piece to the bone it sits on, cm. */
	double FarthestFromItsBone(const AEnemyCharacter& Robot)
	{
		const USkeletalMeshComponent* Parts = EnemiesDeathPartsTest::FindParts(Robot);
		double Distance = Parts ? 0.0 : UE_BIG_NUMBER;
		for (const FName Piece : EnemiesDeathPartsTest::ListPieces(Robot))
		{
			Distance = FMath::Max(Distance, FVector::Dist(Parts->GetBoneLocation(Piece), Robot.GetMesh()->GetBoneLocation(Parts->GetParentBone(Piece))));
		}
		return Distance;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathRobotPoseTest, "TypicalShooter.Enemies.Death.RobotFallsFromItsPose", ShootingTest::Flags)
bool FEnemiesDeathRobotPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathRobotPoseTest;
	using namespace EnemiesDeathPoseTest;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
	if (!TestNotNull(TEXT("Enforcer"), Class))
	{
		return false;
	}
	for (const ECaught Caught : {ECaught::Calm, ECaught::Staggered, ECaught::Attacking, ECaught::Moving, ECaught::Hit})
	{
		const TCHAR* What = NameOf(Caught);
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEnemyCharacter* Robot = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
		F.Tick(0.5f);
		if (Caught == ECaught::Attacking)
		{
			Robot->SetFiring(true);
			F.Tick(0.1f);
		}
		else
		{
			TestTrue(FString::Printf(TEXT("%s: death catches it at that"), What), Lead(F, *Robot, Caught));
		}
		const double Stood = HeightOf(*Robot, TEXT("head"));
		const double Hips = HeightOf(*Robot, TEXT("pelvis"));
		const double Foot = HeightOf(*Robot, TEXT("foot_l"));
		EnemiesTest::Hit(Robot, 100000.f);
		double Jump = LongestStep(F, *Robot, 0.5f * Blend);
		const double Lifted = HeightOf(*Robot, TEXT("foot_l")) - Foot;
		TestTrue(FString::Printf(TEXT("%s: it does not step up (%.0f cm)"), What, Lifted), Lifted < Planted);
		Jump = FMath::Max(Jump, LongestStep(F, *Robot, 0.5f * Blend));
		TestTrue(FString::Printf(TEXT("%s: it falls out of its pose without a jump (%.1f cm in a frame)"), What, Jump), Jump < Snap);
		TestTrue(FString::Printf(TEXT("%s: its pieces go with the body until they drop out (%.0f cm)"), What, FarthestFromItsBone(*Robot)), FarthestFromItsBone(*Robot) < Inside);
		F.Tick(Kneels - Blend);
		const double Sags = HeightOf(*Robot, TEXT("pelvis"));
		TestTrue(FString::Printf(TEXT("%s: a leg gives way first, it is down on a knee (pelvis %.0f of %.0f cm)"), What, Sags, Hips), Sags < Hips * Sunk && Sags > Hips * StillUp);
		TestTrue(FString::Printf(TEXT("%s: and not on the floor yet (head %.0f of %.0f cm)"), What, HeightOf(*Robot, TEXT("head")), Stood), HeightOf(*Robot, TEXT("head")) > Stood * 0.5);
		F.Tick(Fallen - Kneels);
		for (const TCHAR* Bone : Limbs)
		{
			TestTrue(FString::Printf(TEXT("%s: %s lies (%.0f cm)"), What, Bone, HeightOf(*Robot, Bone)), HeightOf(*Robot, Bone) < Low);
		}
	}
	return true;
}

#endif
