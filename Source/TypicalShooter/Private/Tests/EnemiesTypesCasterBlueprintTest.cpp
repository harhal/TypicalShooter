// Tests for the caster's body in BP_Enemy_Caster, the DM-CP Coach Affirmator (Docs/Features/CasterBody.md R2-R4, R9, R13):
// separate parts moving with one skeleton, colliders on the demon and the ring only, between the buffer and the summoner in
// height, acid green - and one zone, the head, that follows its bone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Types/EnemyLookComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Tests/DemonMaskLook.h"
#include "Tests/EnemyBodyBlueprint.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterBlueprintPartsTest, "TypicalShooter.Enemies.Types.CasterBody.Parts", ShootingTest::Flags)
bool FEnemiesTypesCasterBlueprintPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Caster = Spawn(F, EnemyTypesTestContent::Caster);
	const USkeletalMeshComponent* Mesh = Caster->GetMesh();
	if (!TestNotNull(TEXT("A skinned body"), Mesh->GetSkeletalMeshAsset()))
	{
		return false;
	}
	TestParts(*this, *Caster, 3); // the platform, the halo and the mask
	DemonMaskLook::TestMask(*this, *Caster);
	TestColliders(*this, *Caster,
		{TEXT("head"), TEXT("spine_02"), TEXT("pelvis"), TEXT("upperarm_l"), TEXT("lowerarm_r"), TEXT("thigh_r"), TEXT("platform")},
		{TEXT("halo"), TEXT("ear_l"), TEXT("hair_r"), TEXT("tassel_l_01"), TEXT("censer_02"), TEXT("petal_f"), TEXT("sleeve_02_l")});
	const FVector Censer = Mesh->GetBoneLocation(TEXT("censer_02")) - Mesh->GetBoneLocation(TEXT("platform"));
	TestTrue(FString::Printf(TEXT("Faces forward: the censer hangs in front (%s)"), *Censer.ToString()), Censer.X > 5.0);
	const double Height = HeightOf(EnemyTypesTestContent::Caster);
	TestTrue(FString::Printf(TEXT("Taller than the buffer, lower than the summoner (%.0f cm)"), Height),
		Height > HeightOf(EnemyTypesTestContent::Buffer) && Height < HeightOf(EnemyTypesTestContent::Summoner));
	TestTrue(TEXT("Keeps its own textures (not tinted)"), !Caster->GetLook()->bTintBodyMesh);
	const float Hue = EnemyLooks::Hue(Caster->GetLook()->Look.Accent);
	TestTrue(FString::Printf(TEXT("Acid green, between yellow and green (hue %.0f)"), Hue), Hue > 60.f && Hue < 120.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterBlueprintHeadTest, "TypicalShooter.Enemies.Types.CasterBody.HeadIsTheWeakSpot", ShootingTest::Flags)
bool FEnemiesTypesCasterBlueprintHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBodyBlueprint;
	const TCHAR* Type = EnemyTypesTestContent::Caster;
	{
		const ShootingTest::FWorldFixture F(true);
		const AEnemyCharacter* Caster = Spawn(F, Type);
		TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Caster);
		TestTrue(TEXT("One zone, the head"), Spots.Num() == 1 && Spots[0]->Kind == EEnemyWeakSpotKind::Head);
		TestEqual(TEXT("... on its bone"), Caster->GetHeadWeakSpot()->GetAttachSocketName(), FName(TEXT("head")));
	}
	const float Chest = LostToShotAtBone(Type, TEXT("spine_02"));
	const float Head = LostToShotAt(Type, [](const AEnemyCharacter& Caster) { return Caster.GetHeadWeakSpot()->GetComponentLocation(); });
	const float Ring = LostToShotAtBone(Type, TEXT("platform"), FVector(0.0, 50.0, 12.0)); // its side, past the knees
	TestTrue(FString::Printf(TEXT("A shot at the chest wounds (%.1f)"), Chest), Chest > 0.f);
	TestTrue(FString::Printf(TEXT("... at the head harder (%.1f)"), Head), Head > Chest);
	TestEqual(TEXT("... at the ring like at the body"), Ring, Chest);
	TestEqual(TEXT("The censer stops no shots"), LostToShotAtBone(Type, TEXT("censer_02"), FVector(0.0, 0.0, -12.0)), 0.f);
	TestEqual(TEXT("... nor does the halo beside the head"), LostToShotAtBone(Type, TEXT("halo"), FVector(0.0, 35.0, 0.0)), 0.f);
	return true;
}

#endif
