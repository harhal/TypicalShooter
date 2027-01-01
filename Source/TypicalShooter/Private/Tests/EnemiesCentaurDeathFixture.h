// How the centaur boss's death looks, for the tests of it (Docs/Features/DeathEffects.md R9, R9a).

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemiesDeathPartsLook.h"

namespace CentaurDeathTest
{
	struct FBlast
	{
		float Time = 0.f;
		double Size = 0.0;
		FName Bone;
	};

	/** The blasts over the body in what it plays now, in the order of time; sparks of joints are not blasts. */
	inline TArray<FBlast> FindBlasts(const AEnemyCentaur& Boss)
	{
		TArray<FBlast> Blasts;
		const UAnimInstance* Anim = Boss.GetMesh()->GetAnimInstance();
		const UAnimMontage* Fall = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
		TArray<const UAnimSequenceBase*> Clips;
		for (const FSlotAnimationTrack& Slot : Fall ? Fall->SlotAnimTracks : TArray<FSlotAnimationTrack>())
		{
			for (const FAnimSegment& Segment : Slot.AnimTrack.AnimSegments)
			{
				Clips.Add(Segment.GetAnimReference());
			}
		}
		for (const UAnimSequenceBase* Clip : Clips)
		{
			for (const FAnimNotifyEvent& Event : Clip->Notifies)
			{
				// By name: the game does not link to the module of this notify.
				const UObject* Notify = Event.Notify;
				const FObjectPropertyBase* Effect = Notify ? FindFProperty<FObjectPropertyBase>(Notify->GetClass(), TEXT("Template")) : nullptr;
				const UObject* System = Effect ? Effect->GetObjectPropertyValue_InContainer(Notify) : nullptr;
				if (System && System->GetName().Contains(TEXT("Blast")))
				{
					const FStructProperty* Scale = FindFProperty<FStructProperty>(Notify->GetClass(), TEXT("Scale"));
					const FNameProperty* Socket = FindFProperty<FNameProperty>(Notify->GetClass(), TEXT("SocketName"));
					Blasts.Add({Event.GetTriggerTime(), Scale->ContainerPtrToValuePtr<FVector>(Notify)->X, Socket->GetPropertyValue_InContainer(Notify)});
				}
			}
		}
		Blasts.Sort([](const FBlast& A, const FBlast& B) { return A.Time < B.Time; });
		return Blasts;
	}

	inline TArray<UEnemyTankComponent*> Tanks(const AEnemyCharacter& Boss)
	{
		TArray<UEnemyTankComponent*> Found;
		Boss.GetComponents(Found);
		return Found;
	}

	/** Meshes of Tank in sight: of the whole one, or the frame that is left of a blown one. */
	inline int32 CountSeen(const UEnemyTankComponent& Tank)
	{
		int32 Seen = 0;
		for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(Tank.GetOwner()))
		{
			const bool bOnTank = Part->GetAttachParent() == &Tank || Part->GetAttachSocketName() == Tank.GetAttachSocketName();
			Seen += bOnTank && Part->IsVisible() && !Part->bHiddenInGame ? 1 : 0;
		}
		return Seen;
	}

	/** The body itself is out of sight, whole and in pieces. */
	inline bool IsBodyGone(const AEnemyCharacter& Boss)
	{
		for (const USkeletalMeshComponent* Mesh : TInlineComponentArray<USkeletalMeshComponent*>(&Boss))
		{
			if (Mesh->IsVisible() && !Mesh->bHiddenInGame)
			{
				return false;
			}
		}
		return true;
	}

	/** Seconds until the heaps lie there instead of the body. */
	inline float TimeToHeaps(const AEnemyCharacter& Boss) { return Boss.DeathLifeSpan + 0.1f; }
}

#endif
