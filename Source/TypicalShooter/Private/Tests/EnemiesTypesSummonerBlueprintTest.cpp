// Tests for the summoner's body in BP_Enemy_Summoner, the DM-HR Human Resources (Docs/Features/SummonerBody.md R3, R4, R7, R9):
// separate parts moving with one skeleton, colliders on the bones of the demon only, taller than the buffer - and one zone,
// the head, that follows its bone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Tests/DemonMaskLook.h"
#include "Tests/EnemyBodyBlueprint.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBlueprintPartsTest, "TypicalShooter.Enemies.Types.SummonerBody.Parts", ShootingTest::Flags)
bool FEnemiesTypesSummonerBlueprintPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Summoner = Spawn(F, EnemyTypesTestContent::Summoner);
	const USkeletalMeshComponent* Mesh = Summoner->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TestParts(*this, *Summoner, 3); // the coat, the megaphone and the mask
	DemonMaskLook::TestMask(*this, *Summoner);
	TestColliders(*this, *Summoner,
		{TEXT("head"), TEXT("spine_02"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_r"), TEXT("thigh_r"), TEXT("calf_l")},
		{TEXT("coat_l_b_01"), TEXT("tail_03"), TEXT("ear_l"), TEXT("megaphone"), TEXT("badge_02")});
	const FVector Badge = Mesh->GetBoneLocation(TEXT("badge_02")) - Mesh->GetBoneLocation(TEXT("spine_02"));
	TestTrue(FString::Printf(TEXT("Faces forward: the badge hangs on the chest (%s)"), *Badge.ToString()), Badge.X > 5.0);
	TestTrue(TEXT("Taller than the buffer"), HeightOf(EnemyTypesTestContent::Summoner) > HeightOf(EnemyTypesTestContent::Buffer));
	TestTrue(TEXT("Keeps its own textures (not tinted)"), !Summoner->GetLook()->bTintBodyMesh);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerBlueprintHeadTest, "TypicalShooter.Enemies.Types.SummonerBody.HeadIsTheWeakSpot", ShootingTest::Flags)
bool FEnemiesTypesSummonerBlueprintHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const TCHAR* Type = EnemyTypesTestContent::Summoner;
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemyCharacter* Summoner = Spawn(F, Type);
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Summoner);
		TestTrue(TEXT("One zone, the head"), Spots.Num() == 1 && Spots[0]->Kind == EEnemyWeakSpotKind::Head);
		TestEqual(TEXT("... on its bone"), Summoner->GetHeadWeakSpot()->GetAttachSocketName(), FName(TEXT("head")));
	}
	const float Chest = LostToShotAtBone(Type, TEXT("spine_02"));
	const float Head = LostToShotAt(Type, [](const AEnemyCharacter& Summoner) { return Summoner.GetHeadWeakSpot()->GetComponentLocation(); });
	TestTrue(FString::Printf(TEXT("A shot at the chest wounds (%.1f)"), Chest), Chest > 0.f);
	TestTrue(FString::Printf(TEXT("... at the head harder (%.1f)"), Head), Head > Chest);
	TestEqual(TEXT("The megaphone stops no shots"), LostToShotAtBone(Type, TEXT("megaphone")), 0.f);
	TestEqual(TEXT("... nor does the hem of the coat"), LostToShotAtBone(Type, TEXT("coat_l_s_02")), 0.f);
	return true;
}

#endif
