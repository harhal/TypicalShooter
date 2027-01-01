// A dying demon falls limp out of the pose its death caught it in (Docs/Features/DeathEffects.md R4), in the hand-edited blueprints.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesDeathPoseTest
{
	constexpr float Frame = 1.f / 60.f;
	/** The old pose gives way to the fall within this; s. */
	constexpr float Blend = 0.15f;
	/** Farther than this in one frame of the blend a bone did not start to fall, it jumped; cm. */
	constexpr double Snap = 9.0;
	/** A head that is higher is still held up by something; cm over the floor. */
	constexpr double Low = 55.0;

	const TCHAR* const Limbs[] = {TEXT("pelvis"), TEXT("spine_02"), TEXT("head"), TEXT("hand_l"), TEXT("hand_r")};

	TArray<FVector> PoseOf(const AEnemyCharacter& Enemy)
	{
		TArray<FVector> Pose;
		for (const TCHAR* Bone : Limbs)
		{
			Pose.Add(Enemy.GetMesh()->GetBoneLocation(Bone));
		}
		return Pose;
	}

	double Farthest(const TArray<FVector>& From, const TArray<FVector>& To)
	{
		double Distance = 0.0;
		for (int32 Index = 0; Index < From.Num(); ++Index)
		{
			Distance = FMath::Max(Distance, FVector::Dist(From[Index], To[Index]));
		}
		return Distance;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathPoseTest, "TypicalShooter.Enemies.Death.DemonFallsFromItsPose", ShootingTest::Flags)
bool FEnemiesDeathPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathPoseTest;
	for (const TCHAR* Name : {EnemyTypesTestContent::Buffer, EnemyTypesTestContent::Summoner, EnemyTypesTestContent::Caster})
	{
		for (const bool bStaggered : {false, true})
		{
			UClass* Class = EnemyTypesTestContent::LoadTypeClass(Name);
			if (!TestNotNull(Name, Class))
			{
				break;
			}
			const FString What = FString::Printf(TEXT("%s, %s"), Name, bStaggered ? TEXT("staggered") : TEXT("calm"));
			const ShootingTest::FWorldFixture F(true);
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AEnemyCharacter* Demon = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
			F.Tick(0.5f);
			if (bStaggered)
			{
				Demon->GetStagger()->Stagger(1.f);
				F.Tick(0.4f);
			}
			TArray<FVector> Pose = PoseOf(*Demon);
			EnemiesTest::Hit(Demon, 100000.f);
			double Jump = 0.0;
			for (float Passed = 0.f; Passed < Blend; Passed += Frame)
			{
				F.Tick(Frame, Frame);
				const TArray<FVector> Next = PoseOf(*Demon);
				Jump = FMath::Max(Jump, Farthest(Pose, Next));
				Pose = Next;
			}
			TestTrue(FString::Printf(TEXT("%s: it falls out of its pose without a jump (%.1f cm in a frame)"), *What, Jump), Jump < Snap);
			F.Tick(1.f);
			const double Floor = Demon->GetMesh()->GetComponentLocation().Z;
			const double Head = Demon->GetMesh()->GetBoneLocation(TEXT("head")).Z - Floor;
			TestTrue(FString::Printf(TEXT("%s: nothing holds its head up any more (%.0f cm)"), *What, Head), Head < Low);
			const FVector Lies = Demon->GetMesh()->GetBoneLocation(TEXT("pelvis"));
			F.Tick(0.2f);
			TestTrue(FString::Printf(TEXT("%s: it has come to rest"), *What), FVector::Dist2D(Lies, Demon->GetMesh()->GetBoneLocation(TEXT("pelvis"))) < 5.0);
		}
	}
	return true;
}

#endif
