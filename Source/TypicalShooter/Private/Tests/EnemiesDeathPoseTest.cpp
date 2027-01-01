// A dying demon falls limp out of the pose its death caught it in (Docs/Features/DeathEffects.md R4), in the hand-edited blueprints.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Algo/AnyOf.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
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
	/** The muscles do not let go at once: this long after death the head has lost little of its height; s. */
	constexpr float Sagging = 0.4f;
	constexpr double StillHeld = 0.75;
	/** The fall is over by then, s after death. */
	constexpr float Fallen = 1.95f;
	/** A limp tail lies on the floor, it does not arch; cm over the floor. */
	constexpr double TailLow = 40.0;
	const TCHAR* const TailEnd[] = {TEXT("tail_03"), TEXT("tail_04"), TEXT("tail_05"), TEXT("tail_06")};

	const TCHAR* const Limbs[] = {TEXT("pelvis"), TEXT("spine_02"), TEXT("head"), TEXT("hand_l"), TEXT("hand_r")};

	/** What death catches the demon at. */
	enum class ECaught : uint8 { Calm, Staggered, Attacking, Moving };

	const TCHAR* NameOf(ECaught Caught)
	{
		const TCHAR* const Names[] = {TEXT("calm"), TEXT("staggered"), TEXT("attacking"), TEXT("moving")};
		return Names[static_cast<int32>(Caught)];
	}

	/** False when it did not do what it was led to. */
	bool Lead(const ShootingTest::FWorldFixture& F, AEnemyCharacter& Demon, ECaught Caught)
	{
		constexpr float Led = 0.5f;
		const FGameplayTag Attacks[] = {EnemyTags::Ability_Link.GetTag(), EnemyTags::Ability_Ritual.GetTag(), EnemyTags::Ability_Mark.GetTag()};
		if (Caught == ECaught::Staggered)
		{
			Demon.GetStagger()->Stagger(1.f);
		}
		else if (Caught == ECaught::Attacking)
		{
			AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(400.0, 0.0, 0.0));
			for (const FGameplayTag& Attack : Attacks)
			{
				Demon.GetAbilities()->Use(Attack, Target);
			}
		}
		for (float Passed = 0.f; Passed < Led; Passed += Frame)
		{
			if (Caught == ECaught::Moving)
			{
				Demon.GetCharacterMovement()->Velocity = FVector(0.0, Demon.GetCharacterMovement()->MaxWalkSpeed, 0.0);
			}
			F.Tick(Frame, Frame);
		}
		return Caught != ECaught::Attacking
			|| Algo::AnyOf(Attacks, [&Demon](const FGameplayTag& Attack) { return Demon.GetAbilities()->IsUsing(Attack); });
	}

	double HeightOf(const AEnemyCharacter& Enemy, const TCHAR* Bone)
	{
		return Enemy.GetMesh()->GetBoneLocation(Bone).Z - Enemy.GetMesh()->GetComponentLocation().Z;
	}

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
		for (const ECaught Caught : {ECaught::Calm, ECaught::Staggered, ECaught::Attacking, ECaught::Moving})
		{
			UClass* Class = EnemyTypesTestContent::LoadTypeClass(Name);
			if (!TestNotNull(Name, Class))
			{
				break;
			}
			const FString What = FString::Printf(TEXT("%s, %s"), Name, NameOf(Caught));
			const ShootingTest::FWorldFixture F(true);
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AEnemyCharacter* Demon = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
			F.Tick(0.5f);
			TestTrue(What + TEXT(": death catches it at that"), Lead(F, *Demon, Caught));
			TArray<FVector> Pose = PoseOf(*Demon);
			const double Stood = HeightOf(*Demon, TEXT("head"));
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
			F.Tick(Sagging - Blend);
			const double Sags = HeightOf(*Demon, TEXT("head"));
			TestTrue(FString::Printf(TEXT("%s: its muscles give way one after another, it does not drop at once (head %.0f of %.0f cm)"), *What, Sags, Stood),
				Sags > Stood * StillHeld);
			F.Tick(Fallen - Sagging);
			const double Head = HeightOf(*Demon, TEXT("head"));
			TestTrue(FString::Printf(TEXT("%s: nothing holds its head up any more (%.0f cm)"), *What, Head), Head < Low);
			for (const TCHAR* Bone : TailEnd)
			{
				if (Demon->GetMesh()->GetBoneIndex(Bone) != INDEX_NONE)
				{
					TestTrue(FString::Printf(TEXT("%s: %s lies limp (%.0f cm)"), *What, Bone, HeightOf(*Demon, Bone)), HeightOf(*Demon, Bone) < TailLow);
				}
			}
			const FVector Lies = Demon->GetMesh()->GetBoneLocation(TEXT("pelvis"));
			F.Tick(0.2f);
			TestTrue(FString::Printf(TEXT("%s: it has come to rest"), *What), FVector::Dist2D(Lies, Demon->GetMesh()->GetBoneLocation(TEXT("pelvis"))) < 5.0);
		}
	}
	return true;
}

#endif
