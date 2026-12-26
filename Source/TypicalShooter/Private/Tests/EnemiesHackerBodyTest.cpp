// The hacker's body (Docs/Features/EnemyTactics.md): a skinned mesh on the mannequin's skeleton, so the humanoid animations
// play on it, with its only weak spot on the head's bone, so it follows the pose; the body shows it itself, without the grey box
// marker.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesHackerBodyTest
{
	bool FollowsBody(const UEnemyWeakSpotComponent* Spot, const USkeletalMeshComponent& Body)
	{
		return Spot && Spot->GetAttachParent() == &Body && Body.GetBoneIndex(Spot->GetAttachSocketName()) != INDEX_NONE;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesHackerBodyTest, "TypicalShooter.Enemies.Types.Hacker.Body", ShootingTest::Flags)
bool FEnemiesHackerBodyTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesHackerBodyTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Shooter = GetDefault<AEnemyCharacter>(LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath));
	const AEnemyHacker* Hacker = F.World->SpawnActor<AEnemyHacker>(EnemyTypesTestContent::LoadTypeClass(TEXT("Hacker")));
	if (!TestNotNull(TEXT("BP_Enemy_Hacker"), Hacker) || !TestNotNull(TEXT("Its body mesh"), Hacker->GetMesh()->GetSkeletalMeshAsset()))
	{
		return false;
	}
	USkeletalMeshComponent& Body = *Hacker->GetMesh();
	TestTrue(TEXT("On the shooter's skeleton"), Body.GetSkeletalMeshAsset()->GetSkeleton() == Shooter->GetMesh()->GetSkeletalMeshAsset()->GetSkeleton());
	TestTrue(TEXT("Animated"), Body.GetAnimClass() != nullptr);
	TestTrue(TEXT("The head spot follows the body"), FollowsBody(Hacker->GetHeadWeakSpot(), Body));

	TestNull(TEXT("No marker over the face"), Hacker->GetHeadWeakSpot()->GetMarker());
	return true;
}

#endif
