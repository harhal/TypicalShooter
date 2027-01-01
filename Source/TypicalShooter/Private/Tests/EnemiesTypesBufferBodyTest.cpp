// Tests for the buffer's body, the DM-09 War Manager (Docs/Features/BufferBody.md),
// BP_Enemy_Buffer in a bare world: the clip its animation blueprint picks - separate parts moving with one skeleton, colliders on the bones of the demon, the chair
// and the tablet, the zones and the beam on their bones, a shot at the tablet breaking the link, a hit rocking the pose, the
// screens lit only by a link, and the death clip instead of a ragdoll.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Shooting/HealthComponent.h"
#include "Tests/DemonMaskLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"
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

	bool Plays(const AEnemyBuffer& Buffer, const TCHAR* Clip)
	{
		return RockedEnemies::PlayingClip(Buffer) == FString(TEXT("A_WarManager_")) + Clip;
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
	using namespace EnemiesTypesBufferBodyTest;
	using EReaction = EBufferBodyReaction;
	const ShootingTest::FWorldFixture F(true);
	AEnemyBuffer* Buffer = RockedEnemies::Spawn<AEnemyBuffer>(F, EnemyTypesTestContent::Buffer);
	Buffer->SetActorTickEnabled(false); // the test tells the body what it reacts to, not the buffer
	UBufferBodyComponent& Body = *Buffer->GetBody();
	UEnemyTelegraphComponent* Telegraph = Buffer->FindComponentByClass<UEnemyTelegraphComponent>();
	const auto Expect = [this, &F, Buffer](const TCHAR* What, const TCHAR* Clip, const float Seconds = 0.3f, const bool bFlying = false)
	{
		for (float Time = 0.f; Time < Seconds; Time += Frame)
		{
			Buffer->GetCharacterMovement()->Velocity = FVector(bFlying ? Buffer->GetCharacterMovement()->MaxWalkSpeed : 0.f, 0.f, 0.f);
			F.Tick(Frame, Frame);
		}
		TestEqual(What, RockedEnemies::PlayingClip(*Buffer), FString(TEXT("A_WarManager_")) + Clip);
	};
	Expect(TEXT("At rest: idle"), TEXT("Idle"));
	Telegraph->Start(EEnemyTelegraphKind::Link, TNumericLimits<float>::Max(), FVector::ZeroVector, Buffer);
	Expect(TEXT("Linked: the tablet raised"), TEXT("Link"));
	Expect(TEXT("Flying, linked or not"), TEXT("Fly"), 0.5f, true);
	Expect(TEXT("Stops: swings over"), TEXT("FlyStop"));
	Expect(TEXT("Then the link again"), TEXT("Link"), 2.f);

	Telegraph->Cancel();
	Body.SetReaction(EReaction::LinkBreak);
	Expect(TEXT("The link broke"), TEXT("LinkBreak"));
	Expect(TEXT("... to the end even in flight"), TEXT("LinkBreak"), 0.3f, true);
	Expect(TEXT("Once: idle while it cools down"), TEXT("Idle"), 2.f);
	Body.SetReaction(EReaction::None);
	Expect(TEXT("... and stays idle"), TEXT("Idle"));

	Body.SetReaction(EReaction::Stagger);
	Expect(TEXT("Staggered"), TEXT("Stagger"));
	Body.SetReaction(EReaction::LinkBreak);
	Expect(TEXT("A weaker reaction after it does not cut in"), TEXT("Stagger"));
	Expect(TEXT("... nor play later"), TEXT("Idle"), 1.3f);
	Body.SetReaction(EReaction::Stagger);
	Expect(TEXT("Staggered again"), TEXT("Stagger"));
	Body.SetReaction(EReaction::Death);
	Expect(TEXT("Dead: at once"), TEXT("DeathFall"), 0.1f);
	Expect(TEXT("... for good"), TEXT("DeathFall"), 4.f);
	const double DeadHead = RockedEnemies::Bone(*Buffer, TEXT("head")).GetLocation().Z;

	const AEnemyBuffer* Found = RockedEnemies::Spawn<AEnemyBuffer>(F, EnemyTypesTestContent::Buffer, FVector(0.0, 1000.0, 0.0));
	F.Tick(0.1f);
	const double CalmHead = RockedEnemies::Bone(*Found, TEXT("head")).GetLocation().Z;
	Found->GetBody()->OnReactionChanged.Broadcast(EReaction::Death, true);
	F.Tick(0.3f);
	const double FoundHead = RockedEnemies::Bone(*Found, TEXT("head")).GetLocation().Z;
	TestTrue(FString::Printf(TEXT("Seen for the first time already dead: lies at once (the head at %.0f, calm %.0f, dead %.0f cm)"),
		FoundHead, CalmHead, DeadHead), FMath::Abs(FoundHead - DeadHead) < 5.0 && FoundHead < CalmHead - 10.0);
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
	const TArray<USkeletalMeshComponent*> Parts = PartsOf(*Buffer);
	TestTrue(FString::Printf(TEXT("The chair, tablet, cup, jacket, screens and mask are parts of their own (%d)"), Parts.Num()), Parts.Num() >= 6);
	DemonMaskLook::TestMask(*this, *Buffer);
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
	TestTrue(TEXT("Alone: idle"), Plays(*Buffer, TEXT("Idle")));

	EnemiesTest::SpawnEnemy(F, FVector(0.f, 500.f, 0.f), 0.f);
	Buffer->GetAbilities()->Use(EnemyTags::Ability_Link, nullptr);
	F.Tick(1.f);
	TestNotNull(TEXT("Linked"), Buffer->GetLinkedAlly());
	TestTrue(TEXT("The screens light up"), LinkPartsAre(*Buffer, true));
	TestTrue(TEXT("The tablet is raised"), Plays(*Buffer, TEXT("Link")));
	const FVector Tablet = Mesh->GetBoneLocation(TEXT("tablet"));
	TestTrue(TEXT("The core sits on the tablet"), Buffer->GetEmitter()->GetAttachSocketName() == TEXT("tablet")
		&& FVector::Dist(Buffer->GetEmitter()->GetComponentLocation(), Tablet) <= 15.f);
	TestTrue(TEXT("The head zone sits on the head"), Buffer->GetHeadWeakSpot()->GetAttachSocketName() == TEXT("head")
		&& FVector::Dist(Buffer->GetHeadWeakSpot()->GetComponentLocation(), Mesh->GetBoneLocation(TEXT("head"))) <= 25.f);
	const UStaticMeshComponent* Beam = Buffer->GetBeam()->GetBeamMesh();
	const FVector HalfBeam = 0.5 * Beam->Bounds.BoxExtent.Size() * 2.0 * Beam->GetUpVector();
	TestTrue(TEXT("The beam starts at the tablet"), FVector::Dist(Beam->GetComponentLocation() - HalfBeam, Tablet) <= 25.f);

	Shoot(F, Buffer->GetEmitter()->GetComponentLocation(), 1.f);
	TestTrue(TEXT("A shot at the tablet wounds"), Buffer->GetHealth()->GetHealth() < Buffer->GetHealth()->GetMaxHealth());
	TestNull(TEXT("... and breaks the link"), Buffer->GetLinkedAlly());
	TestTrue(TEXT("The screens go out"), LinkPartsAre(*Buffer, false));
	TestTrue(TEXT("The body nods"), Plays(*Buffer, TEXT("LinkBreak")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBodyRockTest, "TypicalShooter.Enemies.Types.BufferBody.RocksAndDies", ShootingTest::Flags)
bool FEnemiesTypesBufferBodyRockTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferBodyTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyBuffer* Buffer = Spawn(F);
	const USkeletalMeshComponent* Mesh = Buffer->GetMesh();
	const double Before = Mesh->GetBoneLocation(TEXT("head")).X;
	Shoot(F, Mesh->GetBoneLocation(TEXT("spine_02")), 5.f);
	double Back = 0.0;
	for (int32 Step = 0; Step < 30; ++Step)
	{
		F.Tick(Frame, Frame);
		Back = FMath::Max(Back, Before - Mesh->GetBoneLocation(TEXT("head")).X);
	}
	TestTrue(FString::Printf(TEXT("A shot from the front rocks the chair back with the demon (%.1f cm)"), Back), Back > 3.0);

	Buffer->GetCharacterMovement()->Velocity = FVector(Buffer->GetCharacterMovement()->MaxWalkSpeed, 0.f, 0.f);
	F.Tick(Frame, Frame);
	TestTrue(TEXT("Moving: flies"), Plays(*Buffer, TEXT("Fly")));

	EnemiesTest::Hit(Buffer, 1000.f);
	F.Tick(0.1f);
	TestTrue(TEXT("Dies playing its death clip"), Plays(*Buffer, TEXT("DeathFall")));
	TestFalse(TEXT("No ragdoll"), Buffer->GetDeathRagdoll()->IsRagdolling());
	const TWeakObjectPtr<AEnemyBuffer> Weak = Buffer;
	const UAnimSequenceBase* Death = LoadObject<UAnimSequenceBase>(nullptr,
		TEXT("/Game/Enemies/Animations/Common/Common/Common/A_WarManager_DeathFall.A_WarManager_DeathFall"));
	F.Tick(Death ? Death->GetPlayLength() : 0.f);
	TestTrue(TEXT("The body stays while the clip plays"), Weak.IsValid());
	return true;
}

#endif
