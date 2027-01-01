// Robots crumble into cubes of their own colours and leave a pile of the same cubes (Docs/Features/DeathEffects.md R6-R8), in the
// hand-edited blueprints. A robot joins the list when it gets its cubes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/Material.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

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
		const float Fall = FallOf(*Robot);
		TestTrue(FString::Printf(TEXT("%s: it crumbles into cubes"), Name), Fall > 0.f);
		const UMaterial* Cubes = Fall > 0.f ? FindParts(*Robot)->GetMaterial(0)->GetMaterial() : nullptr;
		F.Tick(0.3f);
		TestTrue(FString::Printf(TEXT("%s: the cubes go on falling"), Name), FallOf(*Robot) > Fall);
		const TWeakObjectPtr<AEnemyCharacter> Body = Robot;
		F.Tick(Robot->GetLifeSpan() + 0.2f);
		TestFalse(FString::Printf(TEXT("%s: the body is gone"), Name), Body.IsValid());
		const TArray<AScrapPile*> Piles = F.World->GetSubsystem<UScrapPileSubsystem>()->GetPiles();
		if (TestEqual(FString::Printf(TEXT("%s: its pile lies"), Name), Piles.Num(), 1))
		{
			const UStaticMeshComponent* Seen = Piles[0]->FindComponentByClass<UStaticMeshComponent>();
			TestTrue(FString::Printf(TEXT("%s: the pile is seen"), Name), Seen && Seen->GetStaticMesh());
			TestTrue(FString::Printf(TEXT("%s: the pile is made of the same cubes"), Name), Seen && Cubes && Seen->GetMaterial(0) && Seen->GetMaterial(0)->GetMaterial() == Cubes);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathCubesInPlaceTest, "TypicalShooter.Enemies.Death.CubesStartFromTheBody", ShootingTest::Flags)
bool FEnemiesDeathCubesInPlaceTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathPartsTest;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
	if (!TestNotNull(TEXT("Enforcer"), Class))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnemyCharacter* Robot = F.World->SpawnActor<AEnemyCharacter>(Class, FVector(0.0, 0.0, 400.0), FRotator::ZeroRotator, Params);
	Robot->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	EnemiesTest::Hit(Robot, 100000.f);
	TestFalse(TEXT("Killed in the air it is not down yet"), Robot->GetDeath()->IsDown());
	const TWeakObjectPtr<AEnemyCharacter> Body = Robot;
	for (int32 Step = 0; Step < 60 && Body.IsValid() && !Body->GetDeath()->IsDown(); ++Step)
	{
		F.Tick(0.03f); // steps as long as those of a slow game: it lands in the middle of one
	}
	F.Tick(0.03f);
	const USkeletalMeshComponent* Cubes = Body.IsValid() ? FindParts(*Robot) : nullptr;
	if (TestNotNull(TEXT("It crumbles where it landed"), Cubes))
	{
		TestEqual(TEXT("The cubes start from the body, not from where it was a step ago"), Cubes->GetComponentLocation(), Robot->GetMesh()->GetComponentLocation(), 0.1f);
	}
	return true;
}

#endif
