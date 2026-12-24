// Tests for the weak spot hit event (enemy tactics R25, R26): the event on every machine with the zone and its place,
// the zone's marker flash and the spark burst, nothing for a body shot, and the contrasting marker on the zone itself.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Algo/Count.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSettings.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSparks.h"
#include "EngineUtils.h"
#include "Tests/EnemiesWeakSpotsTestFixture.h"

namespace EnemiesWeakSpotsEventTest
{
	int32 CountSparks(UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AEnemyWeakSpotSparks> It(World); It; ++It)
		{
			++Count;
		}
		return Count;
	}

	struct FHits
	{
		TArray<TPair<EEnemyWeakSpotKind, FVector>> Hits;
		void Listen(UEnemyWeakSpotComponent& Spot)
		{
			Spot.GetHitDelegate().AddLambda([this](const UEnemyWeakSpotComponent& Hit, const FVector& Location)
			{
				Hits.Add({ Hit.Kind, Location });
			});
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsEventHeadTest, "TypicalShooter.Enemies.WeakSpots.EventHeadShot", ShootingTest::Flags)
bool FEnemiesWeakSpotsEventHeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesWeakSpotsEventTest;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsTest::FScene S(F);
	if (!TestNotNull(TEXT("Head zone"), S.Head))
	{
		return false;
	}
	UEnemyWeakSpotComponent* Head = const_cast<UEnemyWeakSpotComponent*>(S.Head);
	FHits Hits;
	Hits.Listen(*Head);
	TestFalse(TEXT("Not flashing before the hit"), Head->IsFlashing());

	S.Fire(F, Head->GetComponentLocation().Z, 1.f, 0.1f);
	TestEqual(TEXT("One hit event"), Hits.Hits.Num(), 1);
	TestTrue(TEXT("Of the head, at the head"), Hits.Hits.Num() == 1 && Hits.Hits[0].Key == EEnemyWeakSpotKind::Head
		&& FVector::Dist(Hits.Hits[0].Value, Head->GetComponentLocation()) <= Head->GetScaledSphereRadius() + 1.f);
	TestTrue(TEXT("The zone flashes"), Head->IsFlashing());
	TestEqual(TEXT("A spark burst"), CountSparks(F.World), 1);

	F.Tick(GetDefault<UEnemyWeakSpotSettings>()->FlashTime + 0.5f);
	TestFalse(TEXT("The flash ends"), Head->IsFlashing());
	TestEqual(TEXT("The sparks are gone"), CountSparks(F.World), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsEventBodyTest, "TypicalShooter.Enemies.WeakSpots.EventNoneForBody", ShootingTest::Flags)
bool FEnemiesWeakSpotsEventBodyTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesWeakSpotsEventTest;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsTest::FScene S(F);
	if (!TestNotNull(TEXT("Head zone"), S.Head))
	{
		return false;
	}
	FHits Hits;
	Hits.Listen(*const_cast<UEnemyWeakSpotComponent*>(S.Head));
	S.Fire(F, S.Enemy->GetActorLocation().Z, 1.f, 0.1f);
	TestEqual(TEXT("No zone event"), Hits.Hits.Num(), 0);
	TestFalse(TEXT("No flash"), S.Head->IsFlashing());
	TestEqual(TEXT("No sparks"), CountSparks(F.World), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsEventCoreTest, "TypicalShooter.Enemies.WeakSpots.EventCoreShot", ShootingTest::Flags)
bool FEnemiesWeakSpotsEventCoreTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesWeakSpotsEventTest;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsTest::FScene S(F);
	UEnemyWeakSpotComponent* Core = S.AddCore(0.f);
	FHits Hits;
	Hits.Listen(*Core);
	S.Fire(F, Core->GetComponentLocation().Z, 1.f, 0.1f);
	TestTrue(TEXT("A core event"), Hits.Hits.Num() == 1 && Hits.Hits[0].Key == EEnemyWeakSpotKind::Core);
	TestEqual(TEXT("Core x1.5"), S.Lost(), 15.f);
	TestTrue(TEXT("The shooter has no core reaction: it is alive and still"), S.Enemy->GetHealth()->GetHealth() > 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsMarkerTest, "TypicalShooter.Enemies.WeakSpots.EventMarkerVisible", ShootingTest::Flags)
bool FEnemiesWeakSpotsMarkerTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsTest::FScene S(F);
	const UStaticMeshComponent* Marker = S.Head ? S.Head->GetMarker() : nullptr;
	if (!TestNotNull(TEXT("The head has a marker detail"), Marker))
	{
		return false;
	}
	TestTrue(TEXT("Visible, no collision"), Marker->IsVisible() && Marker->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	TestTrue(TEXT("Inside the zone"), Marker->Bounds.SphereRadius <= S.Head->GetScaledSphereRadius() * 1.8f
		&& FVector::Dist(Marker->GetComponentLocation(), S.Head->GetComponentLocation()) < 1.f);
	return true;
}

#endif
