// Tests for the summoner's body in BP_Enemy_Summoner, the DM-HR Human Resources (Docs/Features/SummonerBody.md R3, R4, R7, R9):
// separate parts moving with one skeleton, colliders on the bones of the demon only, taller than the buffer - and one zone,
// the head, that follows its bone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/Types/EnemySummoner.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestShooting.h"

namespace EnemiesTypesSummonerBlueprintTest
{
	/** Held in the air at the origin, without AI. */
	AEnemySummoner* Spawn(const ShootingTest::FWorldFixture& F)
	{
		AEnemySummoner* Summoner = F.World->SpawnActorDeferred<AEnemySummoner>(
			EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Summoner), FTransform::Identity, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Summoner->AutoPossessAI = EAutoPossessAI::Disabled;
		Summoner->FinishSpawning(FTransform::Identity);
		Summoner->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		F.Tick(0.1f);
		return Summoner;
	}

	TArray<USkeletalMeshComponent*> PartsOf(const AEnemySummoner& Summoner)
	{
		TArray<USkeletalMeshComponent*> Parts;
		Summoner.GetComponents(Parts);
		Parts.Remove(Summoner.GetMesh());
		return Parts;
	}

	double HeightOf(const TCHAR* TypeName)
	{
		const USkeletalMesh* Mesh = EnemyTypesTestContent::LoadTypeClass(TypeName)->GetDefaultObject<ACharacter>()->GetMesh()
			->GetSkeletalMeshAsset();
		return Mesh ? Mesh->GetBounds().GetBox().Max.Z : 0.0;
	}

	/** What a 1 damage shot from the front, along -X, through Point takes from a fresh summoner. */
	float LostToShotAt(const TFunctionRef<FVector(const AEnemySummoner&)> Point)
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemySummoner* Summoner = Spawn(F);
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
		Params.Speed = 5000.f;
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(),
			FTransform(FRotator(0.f, 180.f, 0.f), Point(*Summoner) + FVector(300.0, 0.0, 0.0)), Params);
		F.Tick(0.2f);
		return Summoner->GetHealth()->GetMaxHealth() - Summoner->GetHealth()->GetHealth();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBlueprintPartsTest, "TypicalShooter.Enemies.Types.SummonerBody.Parts", ShootingTest::Flags)
bool FEnemiesTypesSummonerBlueprintPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerBlueprintTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemySummoner* Summoner = Spawn(F);
	const USkeletalMeshComponent* Mesh = Summoner->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TArray<USkeletalMeshComponent*> Everything = PartsOf(*Summoner);
	TestEqual(TEXT("The coat and the megaphone are parts of their own"), Everything.Num(), 2);
	for (const USkeletalMeshComponent* Part : Everything)
	{
		TestTrue(Part->GetName() + TEXT(" moves with the body's bones"), Part->LeaderPoseComponent.Get() == Mesh);
		TestEqual(Part->GetName() + TEXT(" takes no shots itself"), Part->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	}
	Everything.Add(Summoner->GetMesh());
	for (const USkeletalMeshComponent* Part : Everything)
	{
		const USkeletalMesh* Asset = Part->GetSkeletalMeshAsset();
		if (TestNotNull(Part->GetName() + TEXT(" has a mesh"), Asset))
		{
			TestEqual(Part->GetName() + TEXT(": 4 LODs"), Asset->GetLODNum(), 4);
			TestTrue(Part->GetName() + TEXT(" has its material"), !Asset->GetMaterials().IsEmpty()
				&& !Asset->GetMaterials().ContainsByPredicate([](const FSkeletalMaterial& Slot) { return !Slot.MaterialInterface; }));
		}
	}

	const UPhysicsAsset* Colliders = Mesh->GetPhysicsAsset();
	for (const TCHAR* Bone : {TEXT("head"), TEXT("spine_02"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_r"), TEXT("thigh_r"), TEXT("calf_l")})
	{
		TestTrue(FString::Printf(TEXT("%s takes shots"), Bone), Colliders && Colliders->FindBodyIndex(Bone) != INDEX_NONE);
	}
	for (const TCHAR* Bone : {TEXT("coat_l_b_01"), TEXT("tail_03"), TEXT("ear_l"), TEXT("megaphone"), TEXT("badge_02")})
	{
		TestTrue(FString::Printf(TEXT("%s is a bone that takes none"), Bone), Mesh->GetBoneIndex(Bone) != INDEX_NONE
			&& Colliders && Colliders->FindBodyIndex(Bone) == INDEX_NONE);
	}
	const FVector Badge = Mesh->GetBoneLocation(TEXT("badge_02")) - Mesh->GetBoneLocation(TEXT("spine_02"));
	TestTrue(FString::Printf(TEXT("Faces forward: the badge hangs on the chest (%s)"), *Badge.ToString()), Badge.X > 5.0);
	TestTrue(TEXT("Taller than the buffer"), HeightOf(EnemyTypesTestContent::Summoner) > HeightOf(EnemyTypesTestContent::Buffer));
	TestTrue(TEXT("Keeps its own textures (not tinted)"), !Summoner->GetLook()->bTintBodyMesh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBlueprintHeadTest, "TypicalShooter.Enemies.Types.SummonerBody.HeadIsTheWeakSpot", ShootingTest::Flags)
bool FEnemiesTypesSummonerBlueprintHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerBlueprintTest;
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemySummoner* Summoner = Spawn(F);
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Summoner);
		TestTrue(TEXT("One zone, the head"), Spots.Num() == 1 && Spots[0]->Kind == EEnemyWeakSpotKind::Head);
		TestEqual(TEXT("... on its bone"), Summoner->GetHeadWeakSpot()->GetAttachSocketName(), FName(TEXT("head")));
	}
	const auto BoneOf = [](const TCHAR* Bone)
	{
		return [Bone](const AEnemySummoner& Summoner) { return Summoner.GetMesh()->GetBoneLocation(Bone); };
	};
	const float Chest = LostToShotAt(BoneOf(TEXT("spine_02")));
	const float Head = LostToShotAt([](const AEnemySummoner& Summoner) { return Summoner.GetHeadWeakSpot()->GetComponentLocation(); });
	TestTrue(FString::Printf(TEXT("A shot at the chest wounds (%.1f)"), Chest), Chest > 0.f);
	TestTrue(FString::Printf(TEXT("... at the head harder (%.1f)"), Head), Head > Chest);
	TestEqual(TEXT("The megaphone stops no shots"), LostToShotAt(BoneOf(TEXT("megaphone"))), 0.f);
	TestEqual(TEXT("... nor does the hem of the coat"), LostToShotAt(BoneOf(TEXT("coat_l_s_02"))), 0.f);
	return true;
}

#endif
