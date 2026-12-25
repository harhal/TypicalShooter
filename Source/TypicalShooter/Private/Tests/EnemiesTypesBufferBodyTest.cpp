// Tests for the buffer's body, the DM-09 War Manager (Docs/Features/BufferBody.md): the clip its state picks, and
// BP_Enemy_Buffer in a bare world - separate parts moving with one skeleton, colliders on the bones of the demon, the chair
// and the tablet, the zones and the beam on their bones, a shot at the tablet breaking the link, a hit rocking the pose, the
// screens lit only by a link, and the death clip instead of a ragdoll.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimSequence.h"
#include "Animation/ClipBlendAnimInstance.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestShooting.h"

namespace EnemiesTypesBufferBodyTest
{
	constexpr float Frame = 1.f / 60.f;

	AEnemyBuffer* Spawn(const ShootingTest::FWorldFixture& F)
	{
		EnemiesTest::SpawnFloor(F);
		const FTransform Place(FVector(0.f, 0.f, 90.f));
		AEnemyBuffer* Buffer = F.World->SpawnActorDeferred<AEnemyBuffer>(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Buffer),
			Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Buffer->AutoPossessAI = EAutoPossessAI::Disabled;
		Buffer->FinishSpawning(Place);
		F.Tick(0.3f);
		return Buffer;
	}

	TArray<USkeletalMeshComponent*> PartsOf(const AEnemyBuffer& Buffer)
	{
		TArray<USkeletalMeshComponent*> Parts;
		Buffer.GetComponents(Parts);
		Parts.Remove(Buffer.GetMesh());
		return Parts;
	}

	UAnimSequenceBase* ClipOf(const AEnemyBuffer& Buffer)
	{
		const UClipBlendAnimInstance* Anim = Cast<UClipBlendAnimInstance>(Buffer.GetMesh()->GetAnimInstance());
		return Anim ? Anim->GetBlend().Current.Clip.Get() : nullptr;
	}

	/** Every tagged part's visibility; false if there is none. */
	bool LinkPartsAre(const AEnemyBuffer& Buffer, const bool bVisible)
	{
		bool bAny = false;
		for (const USkeletalMeshComponent* Part : PartsOf(Buffer))
		{
			if (Part->ComponentHasTag(Buffer.GetBody()->LinkPartsTag))
			{
				bAny = true;
				if (Part->IsVisible() != bVisible)
				{
					return false;
				}
			}
		}
		return bAny;
	}

	/** A shot from the front, along -X, through Point. */
	void Shoot(const ShootingTest::FWorldFixture& F, const FVector& Point, const float Damage)
	{
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
		Params.Speed = 6000.f;
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(),
			FTransform(FRotator(0.f, 180.f, 0.f), Point + FVector(200.f, 0.f, 0.f)), Params);
		F.Tick(6.f * Frame, Frame);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBodyClipTest, "TypicalShooter.Enemies.Types.BufferBody.ClipPick", ShootingTest::Flags)
bool FEnemiesTypesBufferBodyClipTest::RunTest(const FString& Parameters)
{
	using EClip = EBufferBodyClip;
	using EReaction = EBufferBodyReaction;
	FBufferBodyAnimation Body;
	TestEqual(TEXT("At rest: idle"), Body.Update({}), EClip::Idle);
	TestEqual(TEXT("Linked: the tablet raised"), Body.Update({.bLinked = true}), EClip::Link);
	TestEqual(TEXT("Flying, linked or not"), Body.Update({.bLinked = true, .bFlying = true}), EClip::Fly);
	TestEqual(TEXT("Stops: swings over"), Body.Update({.bLinked = true}), EClip::FlyStop);
	TestEqual(TEXT("... to the end"), Body.Update({.bLinked = true}), EClip::FlyStop);
	TestEqual(TEXT("Then the link again"), Body.Update({.bLinked = true, .bFinished = true}), EClip::Link);

	TestEqual(TEXT("The link broke"), Body.Update({.Reaction = EReaction::LinkBreak}), EClip::LinkBreak);
	TestEqual(TEXT("... to the end even in flight"), Body.Update({.Reaction = EReaction::LinkBreak, .bFlying = true}), EClip::LinkBreak);
	TestEqual(TEXT("Once: idle while it cools down"), Body.Update({.Reaction = EReaction::LinkBreak, .bFinished = true}), EClip::Idle);
	TestEqual(TEXT("... and stays idle"), Body.Update({.Reaction = EReaction::LinkBreak}), EClip::Idle);

	TestEqual(TEXT("Staggered"), Body.Update({.Reaction = EReaction::Stagger}), EClip::Stagger);
	TestEqual(TEXT("A weaker reaction after it does not cut in"), Body.Update({.Reaction = EReaction::LinkBreak}), EClip::Stagger);
	TestEqual(TEXT("... nor play later"), Body.Update({.Reaction = EReaction::LinkBreak, .bFinished = true}), EClip::Idle);
	TestEqual(TEXT("Staggered again"), Body.Update({.Reaction = EReaction::Stagger}), EClip::Stagger);
	TestEqual(TEXT("Dead: at once"), Body.Update({.Reaction = EReaction::Death}), EClip::Death);
	TestEqual(TEXT("... for good"), Body.Update({.Reaction = EReaction::Death, .bFinished = true}), EClip::Death);
	TestTrue(TEXT("Idle, flight and link loop, the rest play once"), FBufferBodyAnimation::IsLooped(EClip::Idle)
		&& FBufferBodyAnimation::IsLooped(EClip::Fly) && FBufferBodyAnimation::IsLooped(EClip::Link)
		&& !FBufferBodyAnimation::IsLooped(EClip::FlyStop) && !FBufferBodyAnimation::IsLooped(EClip::LinkBreak)
		&& !FBufferBodyAnimation::IsLooped(EClip::Stagger) && !FBufferBodyAnimation::IsLooped(EClip::Death));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBodyPartsTest, "TypicalShooter.Enemies.Types.BufferBody.Parts", ShootingTest::Flags)
bool FEnemiesTypesBufferBodyPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferBodyTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyBuffer* Buffer = Spawn(F);
	const USkeletalMeshComponent* Mesh = Buffer->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	for (int32 Clip = 0; Clip <= static_cast<int32>(EBufferBodyClip::Death); ++Clip)
	{
		TestNotNull(FString::Printf(TEXT("Clip %d is set"), Clip), Buffer->GetBody()->Clips.Get(static_cast<EBufferBodyClip>(Clip)));
	}
	const TArray<USkeletalMeshComponent*> Parts = PartsOf(*Buffer);
	TestTrue(FString::Printf(TEXT("The chair, tablet, cup, jacket and screens are parts of their own (%d)"), Parts.Num()), Parts.Num() >= 5);
	for (const USkeletalMeshComponent* Part : Parts)
	{
		const FString Name = Part->GetName();
		TestNotNull(Name + TEXT(" has a mesh"), Part->GetSkeletalMeshAsset());
		TestTrue(Name + TEXT(" moves with the body's bones"), Part->LeaderPoseComponent.Get() == Mesh);
		TestEqual(Name + TEXT(" takes no shots itself"), Part->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	}
	for (const USkeletalMeshComponent* Part : Parts)
	{
		TestTrue(Part->GetName() + TEXT(": 4 LODs"), Part->ComponentHasTag(Buffer->GetBody()->LinkPartsTag)
			|| Part->GetSkeletalMeshAsset()->GetLODNum() == 4);
	}
	TArray<const USkeletalMeshComponent*> Everything = {Mesh};
	Everything.Append(Parts);
	for (const USkeletalMeshComponent* Part : Everything)
	{
		const TArray<FSkeletalMaterial>& Materials = Part->GetSkeletalMeshAsset()->GetMaterials();
		TestTrue(Part->GetName() + TEXT(" has its material"), !Materials.IsEmpty() && !Materials.ContainsByPredicate(
			[](const FSkeletalMaterial& Slot) { return Slot.MaterialInterface == nullptr; }));
	}
	TestEqual(TEXT("The demon: 4 LODs"), Mesh->GetSkeletalMeshAsset()->GetLODNum(), 4);

	const UPhysicsAsset* Colliders = Mesh->GetPhysicsAsset();
	for (const TCHAR* Bone : {TEXT("head"), TEXT("spine_02"), TEXT("lowerarm_l"), TEXT("lowerarm_r"), TEXT("calf_l"), TEXT("calf_r"),
		TEXT("chair"), TEXT("tablet")})
	{
		TestTrue(FString::Printf(TEXT("%s takes shots"), Bone), Colliders && Colliders->FindBodyIndex(Bone) != INDEX_NONE);
	}
	for (const TCHAR* Bone : {TEXT("cup"), TEXT("jacket_01"), TEXT("tail_03"), TEXT("screen_01")})
	{
		TestTrue(FString::Printf(TEXT("%s takes none"), Bone), Colliders && Colliders->FindBodyIndex(Bone) == INDEX_NONE);
	}
	const FVector Feet = Mesh->GetBoneLocation(TEXT("foot_l")) - Buffer->GetActorLocation();
	TestTrue(FString::Printf(TEXT("Faces forward (%s)"), *Feet.ToString()), Feet.X > 30.f);
	TestTrue(TEXT("Keeps its own textures (not tinted)"), !Buffer->GetLook()->bTintBodyMesh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBodyLinkTest, "TypicalShooter.Enemies.Types.BufferBody.TabletHoldsTheLink", ShootingTest::Flags)
bool FEnemiesTypesBufferBodyLinkTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferBodyTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyBuffer* Buffer = Spawn(F);
	const USkeletalMeshComponent* Mesh = Buffer->GetMesh();
	TestTrue(TEXT("Alone: no screens"), LinkPartsAre(*Buffer, false));
	TestEqual(TEXT("Alone: idle"), ClipOf(*Buffer), Buffer->GetBody()->Clips.Idle.Get());

	EnemiesTest::SpawnEnemy(F, FVector(0.f, 500.f, 0.f), 0.f);
	F.Tick(1.f);
	TestNotNull(TEXT("Linked"), Buffer->GetLinkedAlly());
	TestTrue(TEXT("The screens light up"), LinkPartsAre(*Buffer, true));
	TestEqual(TEXT("The tablet is raised"), ClipOf(*Buffer), Buffer->GetBody()->Clips.Link.Get());
	const FVector Tablet = Mesh->GetBoneLocation(TEXT("tablet"));
	TestTrue(TEXT("The core sits on the tablet"), Buffer->GetEmitter()->GetAttachSocketName() == TEXT("tablet")
		&& FVector::Dist(Buffer->GetEmitter()->GetComponentLocation(), Tablet) <= 15.f);
	TestTrue(TEXT("The head zone sits on the head"), Buffer->GetHeadWeakSpot()->GetAttachSocketName() == TEXT("head")
		&& FVector::Dist(Buffer->GetHeadWeakSpot()->GetComponentLocation(), Mesh->GetBoneLocation(TEXT("head"))) <= 25.f);
	const UStaticMeshComponent* Beam = Buffer->GetBeam()->GetBeamMesh();
	const FVector HalfBeam = 0.5 * Beam->Bounds.BoxExtent.Size() * 2.0 * Beam->GetForwardVector();
	TestTrue(TEXT("The beam starts at the tablet"), FVector::Dist(Beam->GetComponentLocation() - HalfBeam, Tablet) <= 25.f);

	Shoot(F, Buffer->GetEmitter()->GetComponentLocation(), 1.f);
	TestTrue(TEXT("A shot at the tablet wounds"), Buffer->GetHealth()->GetHealth() < Buffer->GetHealth()->GetMaxHealth());
	TestNull(TEXT("... and breaks the link"), Buffer->GetLinkedAlly());
	TestTrue(TEXT("The screens go out"), LinkPartsAre(*Buffer, false));
	TestEqual(TEXT("The body nods"), ClipOf(*Buffer), Buffer->GetBody()->Clips.LinkBreak.Get());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBodyRockTest, "TypicalShooter.Enemies.Types.BufferBody.RocksAndDies", ShootingTest::Flags)
bool FEnemiesTypesBufferBodyRockTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferBodyTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyBuffer* Buffer = Spawn(F);
	const USkeletalMeshComponent* Mesh = Buffer->GetMesh();
	const UBufferBodyComponent& Body = *Buffer->GetBody();
	const double Before = Mesh->GetBoneLocation(TEXT("head")).X;
	Shoot(F, Mesh->GetBoneLocation(TEXT("spine_02")), 5.f);
	double Back = 0.0;
	for (int32 Step = 0; Step < 30; ++Step)
	{
		F.Tick(Frame, Frame);
		Back = FMath::Max(Back, Before - Mesh->GetBoneLocation(TEXT("head")).X);
	}
	TestTrue(FString::Printf(TEXT("A shot from the front rocks the chair back with the demon (%.1f cm)"), Back), Back > 3.0);
	TestTrue(FString::Printf(TEXT("... within the limit (%.1f deg)"), Body.GetChair().GetTilt().Size()),
		Body.Rocking.MaxTilt > 0.f && Body.GetChair().GetTilt().Size() <= Body.Rocking.MaxTilt + UE_KINDA_SMALL_NUMBER);

	Buffer->GetCharacterMovement()->Velocity = FVector(Buffer->GetCharacterMovement()->MaxWalkSpeed, 0.f, 0.f);
	F.Tick(Frame, Frame);
	TestEqual(TEXT("Moving: flies"), ClipOf(*Buffer), Body.Clips.Fly.Get());

	EnemiesTest::Hit(Buffer, 1000.f);
	F.Tick(0.1f);
	TestEqual(TEXT("Dies playing its death clip"), ClipOf(*Buffer), Body.Clips.Death.Get());
	TestFalse(TEXT("No ragdoll"), Buffer->GetDeathRagdoll()->IsRagdolling());
	const TWeakObjectPtr<AEnemyBuffer> Weak = Buffer;
	F.Tick(Body.Clips.Death ? Body.Clips.Death->GetPlayLength() : 0.f);
	TestTrue(TEXT("The body stays while the clip plays"), Weak.IsValid());
	return true;
}

#endif
