// For tests of enemies whose animation blueprint rocks the pose from hits (the buffer, the summoner): two of them play the
// same clip in step, one is hit, the other shows what the hit changed.

#pragma once

#include "Animation/AnimationAsset.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNode_RelevantAssetPlayerBase.h"
#include "Animation/AnimNode_StateMachine.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/ShootingTestFixture.h"

namespace RockedEnemies
{
	constexpr float Frame = 1.f / 60.f;

	/** Held in the air at Location, without AI. */
	template <class TEnemy>
	TEnemy* Spawn(const ShootingTest::FWorldFixture& F, const TCHAR* Type, const FVector& Location = FVector::ZeroVector)
	{
		const FTransform Transform(Location);
		TEnemy* Enemy = F.World->SpawnActorDeferred<TEnemy>(EnemyTypesTestContent::LoadTypeClass(Type), Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
		Enemy->FinishSpawning(Transform);
		Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		return Enemy;
	}

	/** The bone in the enemy's own space: X its front, Z from the capsule's centre. */
	inline FTransform Bone(const AEnemyCharacter& Enemy, const TCHAR* Name)
	{
		return Enemy.GetMesh()->GetSocketTransform(Name).GetRelativeTransform(Enemy.GetActorTransform());
	}

	/** The clip of the active state of the blueprint's state machine "Clips". */
	inline FString PlayingClip(const AEnemyCharacter& Enemy)
	{
		const UAnimInstance* Anim = Enemy.GetMesh()->GetAnimInstance();
		const int32 Index = Anim ? Anim->GetStateMachineIndex(TEXT("Clips")) : INDEX_NONE;
		const FAnimNode_StateMachine* Machine = Index != INDEX_NONE ? Anim->GetStateMachineInstance(Index) : nullptr;
		const FAnimNode_AssetPlayerRelevancyBase* Player = Machine
			? Anim->GetRelevantAssetPlayerInterfaceFromState(Index, Machine->GetCurrentState()) : nullptr;
		return Player && Player->GetAnimAsset() ? Player->GetAnimAsset()->GetName() : FString();
	}

	template <class TEnemy>
	struct TRocked
	{
		const ShootingTest::FWorldFixture F{true};
		/** The bone the body rocks around. */
		const TCHAR* Pivot;
		TEnemy* Hit;
		TEnemy* Still;

		TRocked(const TCHAR* Type, const TCHAR* InPivot, const FVector& Direction, const float Damage)
			: Pivot(InPivot), Hit(Spawn<TEnemy>(F, Type)), Still(Spawn<TEnemy>(F, Type, FVector(0.0, 1000.0, 0.0)))
		{
			F.Tick(0.5f);
			Push(Direction, Damage);
		}

		void Push(const FVector& Direction, const float Damage) const
		{
			Hit->GetBodyHits()->OnHit.Broadcast(Direction, Damage);
		}

		FVector Moved(const TCHAR* Name) const
		{
			return Bone(*Hit, Name).GetLocation() - Bone(*Still, Name).GetLocation();
		}

		double Turned(const TCHAR* Name) const
		{
			return FMath::RadiansToDegrees(Bone(*Hit, Name).GetRotation().AngularDistance(Bone(*Still, Name).GetRotation()));
		}

		/** The furthest turn of the pivot within Seconds. */
		double Peak(const float Seconds, const float Step = Frame) const
		{
			double Most = 0.0;
			for (float Time = 0.f; Time < Seconds; Time += Step)
			{
				F.Tick(Step, Step);
				Most = FMath::Max(Most, Turned(Pivot));
			}
			return Most;
		}
	};
}
