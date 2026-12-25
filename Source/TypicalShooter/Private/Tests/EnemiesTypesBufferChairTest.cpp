// Tests for the rocking of the buffer's chair (buffer body R6): a hit leans the chair away from the shooter by its damage, a
// burst leans it further but never past the limit, the swings die out whatever the frame rate, what hangs on the chair is
// late - and the bone offsets that put it on the pose turn a bone with its children and nothing above it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/ClipBlendAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/BufferChairSpring.h"
#include "GameFramework/Character.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/ShootingTestFixture.h"

namespace EnemiesTypesBufferChairTest
{
	constexpr float Frame = 1.f / 60.f;

	FBufferChairSpringSettings Settings()
	{
		FBufferChairSpringSettings S;
		S.Frequency = 1.5f;
		S.Damping = 0.2f;
		S.PushPerDamage = 6.f;
		S.MaxTilt = 20.f;
		S.FollowerFrequency = 1.f;
		S.FollowerDamping = 0.3f;
		return S;
	}

	/** The furthest lean along Direction within Seconds; the spring is stepped on. */
	double Furthest(FBufferChairSpring& Spring, const FVector2D& Direction, const float Seconds, const float Step = Frame)
	{
		double Result = 0.0;
		for (float Time = 0.f; Time < Seconds; Time += Step)
		{
			Spring.Step(Step, Settings());
			Result = FMath::Max(Result, FVector2D::DotProduct(Spring.GetTilt(), Direction));
		}
		return Result;
	}

	double LeanOf(const float Damage)
	{
		FBufferChairSpring Spring;
		Spring.Push(FVector::BackwardVector, Damage, Settings());
		return Furthest(Spring, FVector2D(-1.0, 0.0), 0.5f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairPushTest, "TypicalShooter.Enemies.Types.BufferChair.LeansAwayFromTheShooter", ShootingTest::Flags)
bool FEnemiesTypesBufferChairPushTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	FBufferChairSpring Spring;
	Spring.Step(Frame, Settings());
	TestTrue(TEXT("At rest it stands"), Spring.GetTilt().IsNearlyZero());

	Spring.Push(FVector(-1.0, 0.0, -0.5), 10.f, Settings()); // from the front, a little from above
	Spring.Step(Frame, Settings());
	TestTrue(TEXT("Hit from the front: leans back"), Spring.GetTilt().X < 0.0 && FMath::IsNearlyZero(Spring.GetTilt().Y));
	const FVector Top = FBufferChairSpring::ToRotation(FVector2D(-10.0, 0.0)).RotateVector(FVector::UpVector);
	TestTrue(TEXT("Leaning back moves the top back"), Top.X < 0.0 && FMath::IsNearlyZero(Top.Y));
	const FVector Side = FBufferChairSpring::ToRotation(FVector2D(0.0, 10.0)).RotateVector(FVector::UpVector);
	TestEqual(TEXT("Leaning right by the tilt's angle"), FMath::RadiansToDegrees(FMath::Asin(Side.Y)), 10.0, 0.01);

	FBufferChairSpring FromLeft;
	FromLeft.Push(FVector::RightVector, 10.f, Settings());
	FromLeft.Step(Frame, Settings());
	TestTrue(TEXT("Hit from the left: leans right"), FromLeft.GetTilt().Y > 0.0 && FMath::IsNearlyZero(FromLeft.GetTilt().X));

	FBufferChairSpring FromAbove;
	FromAbove.Push(FVector::DownVector, 10.f, Settings());
	FromAbove.Step(Frame, Settings());
	TestTrue(TEXT("Hit straight from above: no side to lean to"), FromAbove.GetTilt().IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairDamageTest, "TypicalShooter.Enemies.Types.BufferChair.MoreDamageLeansFurther", ShootingTest::Flags)
bool FEnemiesTypesBufferChairDamageTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	const double Light = LeanOf(4.f);
	TestTrue(TEXT("A light hit rocks it"), Light > 0.5);
	TestEqual(TEXT("Twice the damage, twice the lean"), LeanOf(8.f), 2.0 * Light, 0.05);

	FBufferChairSpring Burst;
	double Lean = 0.0;
	for (int32 Shot = 0; Shot < 3; ++Shot)
	{
		Burst.Push(FVector::BackwardVector, 4.f, Settings());
		Lean = FMath::Max(Lean, Furthest(Burst, FVector2D(-1.0, 0.0), 0.05f));
	}
	Lean = FMath::Max(Lean, Furthest(Burst, FVector2D(-1.0, 0.0), 0.5f));
	TestTrue(FString::Printf(TEXT("A burst rocks it harder than one shot (%.1f > %.1f)"), Lean, Light), Lean > 2.0 * Light);
	TestTrue(TEXT("Never past the limit"), LeanOf(1000.f) <= Settings().MaxTilt + UE_KINDA_SMALL_NUMBER);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairSettleTest, "TypicalShooter.Enemies.Types.BufferChair.SwingsBackAndSettles", ShootingTest::Flags)
bool FEnemiesTypesBufferChairSettleTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	FBufferChairSpring Spring;
	Spring.Push(FVector::BackwardVector, 10.f, Settings());
	const double Back = Furthest(Spring, FVector2D(-1.0, 0.0), 0.35f);
	const double Forth = Furthest(Spring, FVector2D(1.0, 0.0), 0.5f);
	TestTrue(FString::Printf(TEXT("Swings back past the middle, weaker (%.1f, then %.1f)"), Back, Forth), Forth > 0.5 && Forth < Back);
	Furthest(Spring, FVector2D(1.0, 0.0), 6.f);
	TestTrue(TEXT("Settles"), Spring.GetTilt().Size() < 0.05 && Spring.GetFollowerLag().Size() < 0.05);

	FBufferChairSpring Slow;
	Slow.Push(FVector::BackwardVector, 10.f, Settings());
	TestEqual(TEXT("The same swing at 20 frames per second"), Furthest(Slow, FVector2D(-1.0, 0.0), 0.35f, 0.05f), Back, 0.1 * Back);
	FBufferChairSpring Hitch;
	Hitch.Push(FVector::BackwardVector, 10.f, Settings());
	Hitch.Step(1.5f, Settings());
	TestTrue(TEXT("A long hitch does not blow it up"), Hitch.GetTilt().Size() <= Back);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairLagTest, "TypicalShooter.Enemies.Types.BufferChair.FollowersAreLate", ShootingTest::Flags)
bool FEnemiesTypesBufferChairLagTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferChairTest;
	FBufferChairSpring Spring;
	Spring.Push(FVector::BackwardVector, 10.f, Settings());
	for (int32 Step = 0; Step < 5; ++Step)
	{
		Spring.Step(Frame, Settings());
	}
	TestTrue(TEXT("The chair went back, the followers have not yet"), Spring.GetTilt().X < 0.0 && Spring.GetFollowerLag().X > 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairOffsetsTest, "TypicalShooter.Enemies.Types.BufferChair.BoneOffsetsTurnABone", ShootingTest::Flags)
bool FEnemiesTypesBufferChairOffsetsTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const UClass* Body = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
	ACharacter* Actor = F.World->SpawnActor<ACharacter>();
	USkeletalMeshComponent* Mesh = Actor->GetMesh();
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Mesh->SetSkeletalMeshAsset(Body->GetDefaultObject<ACharacter>()->GetMesh()->GetSkeletalMeshAsset());
	Mesh->SetAnimInstanceClass(UClipBlendAnimInstance::StaticClass());
	F.Tick(0.1f);
	const auto Bone = [Mesh](const TCHAR* Name) { return Mesh->GetSocketTransform(Name, RTS_Component); };
	const FTransform Pelvis = Bone(TEXT("pelvis")), Arm = Bone(TEXT("upperarm_l")), Hand = Bone(TEXT("hand_l"));

	const FQuat Turn(FVector::ForwardVector, FMath::DegreesToRadians(30.0));
	CastChecked<UClipBlendAnimInstance>(Mesh->GetAnimInstance())->SetBoneOffsets({{TEXT("upperarm_l"), Turn}, {TEXT("no_such_bone"), Turn}});
	F.Tick(0.1f);
	TestTrue(TEXT("Nothing above it moves"), Bone(TEXT("pelvis")).Equals(Pelvis, 0.01));
	TestTrue(TEXT("It stays in place"), Bone(TEXT("upperarm_l")).GetLocation().Equals(Arm.GetLocation(), 0.05));
	TestTrue(TEXT("It turns in the mesh's space"), Bone(TEXT("upperarm_l")).GetRotation().Equals(Turn * Arm.GetRotation(), 0.001)
		|| Bone(TEXT("upperarm_l")).GetRotation().Equals(-(Turn * Arm.GetRotation()), 0.001));
	const FVector Expected = Arm.GetLocation() + Turn.RotateVector(Hand.GetLocation() - Arm.GetLocation());
	TestTrue(TEXT("Its children go along"), Bone(TEXT("hand_l")).GetLocation().Equals(Expected, 0.1));

	CastChecked<UClipBlendAnimInstance>(Mesh->GetAnimInstance())->SetBoneOffsets({});
	F.Tick(0.1f);
	TestTrue(TEXT("Without offsets: the clip's pose again"), Bone(TEXT("hand_l")).Equals(Hand, 0.05));
	return true;
}

#endif
