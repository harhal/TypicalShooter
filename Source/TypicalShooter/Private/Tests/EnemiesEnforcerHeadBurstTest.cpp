// The Enforcer's head (Docs/Features/Enemies.md): a kill through the head weak spot pops the head off - its mesh goes, the
// neck stump shows, shards and sparks fly - and hurts nobody; a kill through the body leaves the head on. Hits on the
// head show nothing in the world (no marker, flash or sparks): only the crosshair reacts.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSparks.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestShooting.h"

namespace EnemiesEnforcerHeadBurstTest
{
	AEnemyCharacter* SpawnEnforcer(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		UClass* Class = LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy_Enforcer.BP_Enemy_Enforcer_C"));
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AEnemyCharacter* Enemy = Class ? F.World->SpawnActor<AEnemyCharacter>(Class, Location, FRotator(0.f, 180.f, 0.f), Params) : nullptr;
		if (Enemy)
		{
			Enemy->GetCharacterMovement()->SetMovementMode(MOVE_Flying); // no floor: hold still
		}
		return Enemy;
	}

	/** Is the blueprint's component Name shown in the game? Unset without such a component. */
	TOptional<bool> IsShown(const AActor& Actor, const FName Name)
	{
		for (const UStaticMeshComponent* Mesh : TInlineComponentArray<UStaticMeshComponent*>(&Actor))
		{
			if (Mesh->GetFName() == Name)
			{
				return !Mesh->bHiddenInGame;
			}
		}
		return {};
	}

	/** A shot flying along +X at Height, deadly by default. */
	void FireShot(const ShootingTest::FWorldFixture& F, const double Height, const float Damage = 100000.f)
	{
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
		Params.Speed = 5000.f;
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform(FVector(0.0, 0.0, Height)), Params);
		F.Tick(0.2f);
	}

	int32 CountEffects(const ShootingTest::FWorldFixture& F)
	{
		int32 Count = 0;
		for (TActorIterator<AActor> It(F.World); It; ++It)
		{
			Count += It->GetClass()->GetName().Contains(TEXT("HeadBurst")) ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesEnforcerHeadBurstTest, "TypicalShooter.Enemies.Enforcer.HeadKillBurstsHead", ShootingTest::Flags)
bool FEnemiesEnforcerHeadBurstTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesEnforcerHeadBurstTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Enemy = SpawnEnforcer(F, FVector(400.f, 0.f, 0.f));
	const AEnemyCharacter* Neighbour = SpawnEnforcer(F, FVector(400.f, 120.f, 0.f));
	if (!TestNotNull(TEXT("BP_Enemy_Enforcer"), Enemy) || !TestNotNull(TEXT("Its neighbour"), Neighbour))
	{
		return false;
	}
	TestTrue(TEXT("Alive: the head is on"), IsShown(*Enemy, TEXT("Head")).Get(false));
	TestFalse(TEXT("Alive: no stump"), IsShown(*Enemy, TEXT("NeckStump")).Get(true));

	FireShot(F, Enemy->GetHeadWeakSpot()->GetComponentLocation().Z);
	TestTrue(TEXT("Killed"), Enemy->IsDead());
	TestFalse(TEXT("The head is gone"), IsShown(*Enemy, TEXT("Head")).Get(true));
	TestTrue(TEXT("The stump shows"), IsShown(*Enemy, TEXT("NeckStump")).Get(false));
	TestEqual(TEXT("One burst"), CountEffects(F), 1);
	TestEqual(TEXT("The burst is harmless"), Neighbour->GetHealth()->GetHealth(), Neighbour->GetHealth()->GetMaxHealth());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesEnforcerBodyKillTest, "TypicalShooter.Enemies.Enforcer.BodyKillKeepsHead", ShootingTest::Flags)
bool FEnemiesEnforcerBodyKillTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesEnforcerHeadBurstTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Enemy = SpawnEnforcer(F, FVector(400.f, 0.f, 0.f));
	if (!TestNotNull(TEXT("BP_Enemy_Enforcer"), Enemy))
	{
		return false;
	}
	FireShot(F, 0.0);
	TestTrue(TEXT("Killed"), Enemy->IsDead());
	TestTrue(TEXT("The head stays on"), IsShown(*Enemy, TEXT("Head")).Get(false));
	TestFalse(TEXT("No stump"), IsShown(*Enemy, TEXT("NeckStump")).Get(true));
	TestEqual(TEXT("No burst"), CountEffects(F), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesEnforcerQuietHeadTest, "TypicalShooter.Enemies.Enforcer.HeadHitOnlyMovesCrosshair", ShootingTest::Flags)
bool FEnemiesEnforcerQuietHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesEnforcerHeadBurstTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Enemy = SpawnEnforcer(F, FVector(400.f, 0.f, 0.f));
	UEnemyWeakSpotComponent* Head = Enemy ? Enemy->GetHeadWeakSpot() : nullptr;
	if (!TestNotNull(TEXT("The head weak spot"), Head))
	{
		return false;
	}
	TestNull(TEXT("No marker"), Head->GetMarker());
	const TSharedRef<int32> Hits = MakeShared<int32>(0);
	Head->GetHitDelegate().AddLambda([Hits](const UEnemyWeakSpotComponent&, const FVector&) { ++*Hits; });

	FireShot(F, Head->GetComponentLocation().Z, 1.f);
	TestEqual(TEXT("The head was hit"), *Hits, 1);
	TestFalse(TEXT("Survived"), Enemy->IsDead());
	TestFalse(TEXT("No flash"), Head->IsFlashing());
	TestFalse(TEXT("No sparks"), static_cast<bool>(TActorIterator<AEnemyWeakSpotSparks>(F.World)));
	return true;
}

#endif
