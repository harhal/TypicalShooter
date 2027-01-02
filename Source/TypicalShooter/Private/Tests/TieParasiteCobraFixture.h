// Shared by the tests of the tie on a neck: an infected worker with the real blueprints and the bones of the tie.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Abilities/EnemyTieStingAbility.h"
#include "Enemies/Types/TieParasiteAnimInstance.h"
#include "Enemies/Types/TieStingComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteCobraTest
{
	constexpr int32 Joints = 8;

	/** The strike from a neck, as the asset has it; a test may give it another range before the parasite is spawned. */
	inline UEnemyTieStingAbility* GetSting()
	{
		const UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("InfectedWorker"));
		return const_cast<UEnemyTieStingAbility*>(UEnemyTieStingAbility::Find(*Class->GetDefaultObject<AEnemyCharacter>()->GetAbilities(), true));
	}

	/** An aggressive worker at the origin with the parasite on them and a player Yaw degrees to their right. */
	struct FHosted : TieParasiteTest::FScene
	{
		const AOfficeWorker* Worker = nullptr;
		const UTieParasiteAnimInstance* Anim = nullptr;

		FHosted(const double Distance, const double Yaw) : FScene(EnemyTypesTestContent::LoadTypeClass(TEXT("InfectedWorker")))
		{
			Parasite->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // nothing is drawn here
			Anim = Cast<UTieParasiteAnimInstance>(Parasite->GetMesh()->GetAnimInstance());
			Worker = Parasite->GetHost();
			if (Worker)
			{
				SpawnPlayer(Worker->GetActorLocation() * FVector(1.0, 1.0, 0.0) + Distance * (Worker->GetActorRotation() + FRotator(0.0, Yaw, 0.0)).Vector());
			}
		}

		bool IsReady() const { return Worker && Anim; }
		FVector Joint(const int32 Number) const { return Parasite->GetMesh()->GetBoneLocation(*FString::Printf(TEXT("tie_%02d"), Number)); }

		double GetClothLength() const
		{
			double Long = 0.0;
			for (int32 Number = 1; Number < Joints; ++Number)
			{
				Long += FVector::Dist(Joint(Number), Joint(Number + 1));
			}
			return Long;
		}

		/** The cloth has this shape now: the mesh has it and the clip calls for it. */
		bool HasShape(const TCHAR* Shape) const
		{
			return Parasite->GetMesh()->GetSkeletalMeshAsset()->FindMorphTarget(Shape) && Anim->GetCurveValue(Shape) > 0.9f;
		}

		bool Moves(const ETieMove Move, const float Seconds) const
		{
			return Until([this, Move] { return Anim->GetTieMove() == Move && Anim->GetTieWeight() >= 1.f; }, Seconds);
		}
	};
}

#endif
