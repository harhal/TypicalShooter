// The pose death catches an enemy in, and how the fall out of it is measured, for the tests of death.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/AnyOf.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace EnemiesDeathPoseTest
{
	constexpr float Frame = 1.f / 60.f;
	const TCHAR* const Limbs[] = {TEXT("pelvis"), TEXT("spine_02"), TEXT("head"), TEXT("hand_l"), TEXT("hand_r")};

	/** What death catches the enemy at. */
	enum class ECaught : uint8 { Calm, Staggered, Attacking, Moving, Hit };

	inline const TCHAR* NameOf(ECaught Caught)
	{
		const TCHAR* const Names[] = {TEXT("calm"), TEXT("staggered"), TEXT("attacking"), TEXT("moving"), TEXT("hit")};
		return Names[static_cast<int32>(Caught)];
	}

	/** False when it did not do what it was led to. */
	inline bool Lead(const ShootingTest::FWorldFixture& F, AEnemyCharacter& Enemy, ECaught Caught)
	{
		constexpr float Led = 0.5f;
		const FGameplayTag Attacks[] = {EnemyTags::Ability_Link.GetTag(), EnemyTags::Ability_Ritual.GetTag(), EnemyTags::Ability_Mark.GetTag()};
		if (Caught == ECaught::Staggered)
		{
			Enemy.GetStagger()->Stagger(1.f);
		}
		else if (Caught == ECaught::Attacking)
		{
			AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(400.0, 0.0, 0.0));
			for (const FGameplayTag& Attack : Attacks)
			{
				Enemy.GetAbilities()->Use(Attack, Target);
			}
		}
		else if (Caught == ECaught::Hit)
		{
			EnemiesTest::Shoot(Enemy, FVector(-1.0, 0.0, 0.0), 1.f);
		}
		for (float Passed = Caught == ECaught::Hit ? Led - 0.1f : 0.f; Passed < Led; Passed += Frame)
		{
			if (Caught == ECaught::Moving)
			{
				Enemy.GetCharacterMovement()->Velocity = FVector(0.0, Enemy.GetCharacterMovement()->MaxWalkSpeed, 0.0);
			}
			F.Tick(Frame, Frame);
		}
		return Caught != ECaught::Attacking
			|| Algo::AnyOf(Attacks, [&Enemy](const FGameplayTag& Attack) { return Enemy.GetAbilities()->IsUsing(Attack); });
	}

	/** Over the place it stands on, cm. */
	inline double HeightOf(const AEnemyCharacter& Enemy, const TCHAR* Bone)
	{
		return Enemy.GetMesh()->GetBoneLocation(Bone).Z - Enemy.GetMesh()->GetComponentLocation().Z;
	}

	inline TArray<FVector> PoseOf(const AEnemyCharacter& Enemy)
	{
		TArray<FVector> Pose;
		for (const TCHAR* Bone : Limbs)
		{
			Pose.Add(Enemy.GetMesh()->GetBoneLocation(Bone));
		}
		return Pose;
	}

	inline double Farthest(const TArray<FVector>& From, const TArray<FVector>& To)
	{
		double Distance = 0.0;
		for (int32 Index = 0; Index < From.Num(); ++Index)
		{
			Distance = FMath::Max(Distance, FVector::Dist(From[Index], To[Index]));
		}
		return Distance;
	}

	/** The longest way a limb goes in one frame of the next Time seconds, cm. */
	inline double LongestStep(const ShootingTest::FWorldFixture& F, const AEnemyCharacter& Enemy, const float Time)
	{
		double Longest = 0.0;
		TArray<FVector> Pose = PoseOf(Enemy);
		for (float Passed = 0.f; Passed < Time; Passed += Frame)
		{
			F.Tick(Frame, Frame);
			const TArray<FVector> Next = PoseOf(Enemy);
			Longest = FMath::Max(Longest, Farthest(Pose, Next));
			Pose = Next;
		}
		return Longest;
	}
}

#endif
