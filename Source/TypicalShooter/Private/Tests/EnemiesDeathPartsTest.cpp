// Robots fall apart into the parts of their own model and leave their pile (Docs/Features/DeathEffects.md R6-R8), in the
// hand-edited blueprints. A robot joins the list when it gets its parts.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesDeathPartsTest
{
	/** A second body is seen in the place of the whole one. A weapon hangs on a hand of either and is not a body. */
	bool ShowsParts(const AEnemyCharacter& Enemy)
	{
		for (const USkeletalMeshComponent* Mesh : TInlineComponentArray<USkeletalMeshComponent*>(&Enemy))
		{
			if (Mesh != Enemy.GetMesh() && Mesh->GetAttachParent() == Enemy.GetMesh()->GetAttachParent() && Mesh->GetSkeletalMeshAsset() && Mesh->IsVisible() && !Mesh->bHiddenInGame)
			{
				return true;
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathPartsTest, "TypicalShooter.Enemies.Death.RobotFallsApart", ShootingTest::Flags)
bool FEnemiesDeathPartsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathPartsTest;
	for (const TCHAR* Name : {EnemyTypesTestContent::Enforcer})
	{
		UClass* Class = EnemyTypesTestContent::LoadTypeClass(Name);
		if (!TestNotNull(Name, Class))
		{
			continue;
		}
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEnemyCharacter* Robot = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
		F.Tick(0.5f);
		TestTrue(FString::Printf(TEXT("%s: alive it is whole"), Name), Robot->GetMesh()->IsVisible() && !ShowsParts(*Robot));
		EnemiesTest::Hit(Robot, 100000.f);
		F.Tick(0.1f);
		TestFalse(FString::Printf(TEXT("%s: no ragdoll"), Name), Robot->GetDeathRagdoll()->IsRagdolling());
		TestTrue(FString::Printf(TEXT("%s: dead it is in parts"), Name), !Robot->GetMesh()->IsVisible() && ShowsParts(*Robot));
		const TWeakObjectPtr<AEnemyCharacter> Body = Robot;
		F.Tick(Robot->GetLifeSpan() + 0.2f);
		TestFalse(FString::Printf(TEXT("%s: the body is gone"), Name), Body.IsValid());
		const TArray<AScrapPile*> Piles = F.World->GetSubsystem<UScrapPileSubsystem>()->GetPiles();
		if (TestEqual(FString::Printf(TEXT("%s: its pile lies"), Name), Piles.Num(), 1))
		{
			const UStaticMeshComponent* Seen = Piles[0]->FindComponentByClass<UStaticMeshComponent>();
			TestTrue(FString::Printf(TEXT("%s: the pile is seen"), Name), Seen && Seen->GetStaticMesh());
		}
	}
	return true;
}

#endif
