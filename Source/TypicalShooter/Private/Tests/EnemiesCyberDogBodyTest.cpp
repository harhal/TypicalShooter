// Tests for the clips of the cyber dog's body: the crossfade between clips (FClipBlend) and the clip the dog's state picks
// (CyberDogAnimation::Pick).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimSequence.h"
#include "Animation/ClipBlendAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/DeathRagdollComponent.h"
#include "Enemies/Types/CyberDogAnimation.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestEnemies.h"

namespace EnemiesCyberDogBodyTest
{
	/** The dog's body, clips and lights are content of its blueprint. */
	UClass* DogClass() { return EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::CyberDog); }

	const AEnemyCyberDog& Dog() { return *CastChecked<AEnemyCyberDog>(DogClass()->GetDefaultObject()); }

	AEnemyCyberDog* SpawnDog(const ShootingTest::FWorldFixture& F)
	{
		EnemiesTest::SpawnFloor(F);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return F.World->SpawnActor<AEnemyCyberDog>(DogClass(), FVector(0.f, 0.f, 60.f), FRotator::ZeroRotator, Params);
	}

	const UClipBlendAnimInstance* AnimOf(const AEnemyCyberDog& Dog)
	{
		return Cast<UClipBlendAnimInstance>(Dog.GetMesh()->GetAnimInstance());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAnimationClipBlendTest, "TypicalShooter.Animation.ClipBlend.Crossfade", ShootingTest::Flags)
bool FAnimationClipBlendTest::RunTest(const FString& Parameters)
{
	const FCyberDogClips& Clips = EnemiesCyberDogBodyTest::Dog().Clips;
	UAnimSequenceBase* Idle = Clips.Idle;
	UAnimSequenceBase* Run = Clips.Run;
	if (!TestNotNull(TEXT("Idle clip"), Idle) || !TestNotNull(TEXT("Run clip"), Run))
	{
		return false;
	}
	FClipBlend Blend;
	Blend.Play(Idle, true, 1.f, 0.2f);
	TestTrue(TEXT("The first clip plays at once"), Blend.Current.Clip == Idle && Blend.GetAlpha() == 1.f && !Blend.Previous.Clip);
	Blend.Advance(0.5f);
	TestEqual(TEXT("Time runs"), Blend.Current.Time, 0.5f);

	Blend.Play(Idle, true, 2.f, 0.2f);
	TestEqual(TEXT("The same clip goes on (no restart)"), Blend.Current.Time, 0.5f);
	TestEqual(TEXT("... at the new rate"), Blend.Current.Rate, 2.f);

	Blend.Play(Run, true, 1.f, 0.2f);
	TestTrue(TEXT("A new clip starts from its beginning"), Blend.Current.Clip == Run && Blend.Current.Time == 0.f);
	TestTrue(TEXT("The old one fades out"), Blend.Previous.Clip == Idle && Blend.GetAlpha() == 0.f);
	Blend.Advance(0.1f);
	TestEqual(TEXT("Half way through the fade"), Blend.GetAlpha(), 0.5f, 0.01f);
	Blend.Advance(0.2f);
	TestTrue(TEXT("Faded in: the old clip is dropped"), Blend.GetAlpha() == 1.f && !Blend.Previous.Clip);

	Blend.Advance(Run->GetPlayLength());
	TestTrue(TEXT("A loop wraps"), Blend.Current.Time < Run->GetPlayLength() && !Blend.IsFinished());

	Blend.Play(Idle, false, 1.f, 0.f);
	Blend.Advance(Idle->GetPlayLength() + 1.f);
	TestTrue(TEXT("A one-shot holds its last frame"), Blend.Current.Time == Idle->GetPlayLength() && Blend.IsFinished());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogAnimPickTest, "TypicalShooter.Enemies.Types.CyberDog.AnimPick", ShootingTest::Flags)
bool FEnemiesCyberDogAnimPickTest::RunTest(const FString& Parameters)
{
	using CyberDogAnimation::Pick;
	const FCyberDogAnimTuning Tuning = GetDefault<ATestEnemyCyberDog>()->AnimTuning;
	TestEqual(TEXT("Standing: idle"), Pick(EEnemyMeleeState::Idle, 0.f, Tuning).Clip, ECyberDogClip::Idle);
	const CyberDogAnimation::FPick Walk = Pick(EEnemyMeleeState::Idle, 0.5f * (Tuning.IdleSpeed + Tuning.RunSpeed), Tuning);
	TestTrue(TEXT("Slow: walk, looped"), Walk.Clip == ECyberDogClip::Walk && Walk.bLoop);
	const CyberDogAnimation::FPick Run = Pick(EEnemyMeleeState::Idle, Tuning.RunClipSpeed, Tuning);
	TestTrue(TEXT("Fast: run at its own pace"), Run.Clip == ECyberDogClip::Run && Run.bLoop && FMath::IsNearlyEqual(Run.Rate, 1.f));
	TestEqual(TEXT("Faster: the run speeds up"), Pick(EEnemyMeleeState::Idle, 1.5f * Tuning.RunClipSpeed, Tuning).Rate, 1.5f);
	TestEqual(TEXT("... within the limit"), Pick(EEnemyMeleeState::Idle, 10.f * Tuning.RunClipSpeed, Tuning).Rate, Tuning.MaxRate);

	const CyberDogAnimation::FPick WindUp = Pick(EEnemyMeleeState::WindUp, 0.f, Tuning);
	TestTrue(TEXT("Wind-up: the crouch, once, fitted to the wind-up"), WindUp.Clip == ECyberDogClip::WindUp && !WindUp.bLoop && WindUp.bFitToState);
	TestEqual(TEXT("Lunge: the leap even at speed"), Pick(EEnemyMeleeState::Lunge, 1500.f, Tuning).Clip, ECyberDogClip::Lunge);
	const CyberDogAnimation::FPick Recover = Pick(EEnemyMeleeState::Recover, 0.f, Tuning);
	TestTrue(TEXT("Recover: the bite, once, fitted to the pause"), Recover.Clip == ECyberDogClip::Recover && !Recover.bLoop && Recover.bFitToState);
	const CyberDogAnimation::FPick Death = Pick(EEnemyMeleeState::Lunge, 800.f, Tuning, true);
	TestTrue(TEXT("Dead: the death clip, once, whatever it was doing"), Death.Clip == ECyberDogClip::Death && !Death.bLoop && !Death.bFitToState);
	return true;
}

#endif
