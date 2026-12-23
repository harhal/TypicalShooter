// Tests for the cyber dog's animated body (Docs/Features/EnemyTactics.md, "Кибер-пёс: меш"): the crossfade between clips
// (FClipBlend), the clip the dog's state picks (CyberDogAnimation::Pick), and the dog in a bare world - the skinned mesh
// standing on the capsule's bottom with its own textures and no collision of its own, the head weak spot at the mesh's head, the accent lights
// following its bones, the idle / run clips following its speed, and its death played by a clip (no ragdoll: the imported
// physics asset is unusable) while the body stays long enough to show it.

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCyberDogBodyTest, "TypicalShooter.Enemies.Types.CyberDog.Body", ShootingTest::Flags)
bool FEnemiesCyberDogBodyTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCyberDogBodyTest;
	const FCyberDogClips& Clips = Dog().Clips;
	for (const ECyberDogClip Clip : {ECyberDogClip::Idle, ECyberDogClip::Walk, ECyberDogClip::Run, ECyberDogClip::WindUp,
		ECyberDogClip::Lunge, ECyberDogClip::Recover, ECyberDogClip::Death})
	{
		TestNotNull(FString::Printf(TEXT("Clip %d is set"), static_cast<int32>(Clip)), Clips.Get(Clip));
	}

	const ShootingTest::FWorldFixture F(true);
	AEnemyCyberDog* Dog = SpawnDog(F);
	F.Tick(0.3f);
	USkeletalMeshComponent* Mesh = Dog->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TestNotNull(TEXT("A physics asset for the death ragdoll"), Mesh->GetPhysicsAsset());
	TestNotNull(TEXT("Animated by clips"), AnimOf(*Dog));
	TestFalse(TEXT("Keeps its own textures (not tinted)"), Dog->GetLook()->bTintBodyMesh);
	TestEqual(TEXT("No collision of its own (the capsule and weak spots take hits)"), Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	const FBox Body = Mesh->Bounds.GetBox();
	const UCapsuleComponent* Capsule = Dog->GetCapsuleComponent();
	const float Bottom = Capsule->GetComponentLocation().Z - Capsule->GetScaledCapsuleHalfHeight();
	TestTrue(FString::Printf(TEXT("Stands on the capsule's bottom (%.1f vs %.1f)"), Body.Min.Z, Bottom), FMath::Abs(Body.Min.Z - Bottom) <= 6.f);
	TestTrue(TEXT("Not taller than the capsule"), Body.Max.Z <= Capsule->GetComponentLocation().Z + Capsule->GetScaledCapsuleHalfHeight() + 5.f);
	const FVector Size = Body.GetSize();
	TestTrue(FString::Printf(TEXT("Long and low, facing forward (%s)"), *Size.ToString()), Size.X > 1.5f * Size.Y && Size.X > Size.Z);
	TestTrue(TEXT("Centred on the capsule"), FMath::Abs(Body.GetCenter().X - Dog->GetActorLocation().X) <= 10.f);

	const FVector Head = Mesh->GetSocketLocation(TEXT("head"));
	TestTrue(FString::Printf(TEXT("The head weak spot is at the mesh's head (%.0f cm)"),
		FVector::Dist(Head, Dog->GetHeadWeakSpot()->GetComponentLocation())),
		FVector::Dist(Head, Dog->GetHeadWeakSpot()->GetComponentLocation()) <= 20.f);

	const UEnemyLookComponent& Look = *Dog->GetLook();
	TestTrue(TEXT("Only accent lights, no grey box body"), !Look.Look.Parts.IsEmpty() && !Look.Look.Parts.ContainsByPredicate(
		[](const FEnemyLookPart& Part) { return !Part.bAccent; }));
	for (int32 Index = 0; Index < Look.GetPartMeshes().Num(); ++Index)
	{
		const UStaticMeshComponent* Part = Look.GetPartMeshes()[Index];
		const FEnemyLookPart& Spec = Look.Look.Parts[Index];
		TestTrue(FString::Printf(TEXT("Light %d follows bone %s"), Index, *Spec.Bone.ToString()),
			Part->GetAttachParent() == Mesh && Part->GetAttachSocketName() == Spec.Bone && !Spec.Bone.IsNone());
		const FVector Expected = Dog->GetActorTransform().TransformPosition(Spec.Location);
		TestTrue(FString::Printf(TEXT("Light %d sits where authored"), Index), Part->GetComponentLocation().Equals(Expected, 8.f));
	}

	TestEqual(TEXT("Standing: idle"), AnimOf(*Dog)->GetBlend().Current.Clip.Get(), Clips.Idle.Get());
	Dog->GetCharacterMovement()->Velocity = FVector(Dog->GetCharacterMovement()->MaxWalkSpeed, 0.f, 0.f);
	F.Tick(1.f / 60.f, 1.f / 60.f);
	TestEqual(TEXT("Running: run"), AnimOf(*Dog)->GetBlend().Current.Clip.Get(), Clips.Run.Get());

	EnemiesTest::Hit(Dog, 1000.f);
	F.Tick(0.1f);
	TestTrue(TEXT("Dead"), Dog->IsDead());
	TestEqual(TEXT("Dies playing its death clip"), AnimOf(*Dog)->GetBlend().Current.Clip.Get(), Clips.Death.Get());
	TestFalse(TEXT("No ragdoll"), Dog->GetDeathRagdoll()->IsRagdolling());
	TestEqual(TEXT("Still no collision of its own"), Mesh->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	const TWeakObjectPtr<AEnemyCyberDog> Weak = Dog;
	F.Tick(Clips.Death->GetPlayLength());
	TestTrue(TEXT("The body stays while the clip plays"), Weak.IsValid());
	F.Tick(3.f);
	TestFalse(TEXT("... and goes away after"), Weak.IsValid());
	return true;
}

#endif
