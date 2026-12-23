// Tests for hit markers (enemy tactics R26): the look of plain / weak spot / crit markers, the server reporting a
// projectile's hit to its shooter only, and the crosshair showing a marker for a short time.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Character.h"
#include "Shooting/HitMarkerComponent.h"
#include "Tests/EnemiesWeakSpotsTestFixture.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Slate/PixelCrosshair.h"
#include "UI/Slate/PixelHitMarker.h"
#include "UI/Style/HudStyle.h"
#include "Tests/TestShooting.h"

namespace EnemiesWeakSpotsHitMarkerTest
{
	/** A pawn behind the origin (out of the shots' way) with a hit marker component. */
	UHitMarkerComponent* SpawnShooter(const ShootingTest::FWorldFixture& F, const float Y)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACharacter* Shooter = F.World->SpawnActor<ACharacter>(FVector(-300.f, Y, 0.f), FRotator::ZeroRotator, Params);
		UHitMarkerComponent* Markers = NewObject<UHitMarkerComponent>(Shooter);
		Markers->RegisterComponent();
		return Markers;
	}

	void Fire(const ShootingTest::FWorldFixture& F, const float Height, APawn* Shooter, const bool bCrit)
	{
		FProjectileShotParams Params = TestShooting::ShotParams();
		Params.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 1.f);
		Params.bCrit = bCrit;
		AShotProjectile::SpawnShot(F.World, ATestShotProjectile::StaticClass(), FTransform(FVector(0.f, 0.f, Height)), Params, Shooter, Shooter);
		F.Tick(0.2f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsHitMarkerLookTest, "TypicalShooter.Enemies.WeakSpots.HitMarkerLook", ShootingTest::Flags)
bool FEnemiesWeakSpotsHitMarkerLookTest::RunTest(const FString& Parameters)
{
	using namespace PixelHitMarker;
	const float Duration = UCombatHudSettings::Get().HitMarkerTime;
	const FHitMarker Plain;
	const FHitMarker Zone{ true, false };
	const FHitMarker Crit{ false, true };
	TestTrue(TEXT("Plain: small"), For(Plain).Length > 0 && For(Plain).Length < For(Zone).Length);
	TestTrue(TEXT("Plain: white text colour"), For(Plain).Color == EHudColor::Text);
	TestTrue(TEXT("Weak spot: gold"), For(Zone).Color == EHudColor::Interactive);
	TestTrue(TEXT("Crit: red"), For(Crit).Color == EHudColor::Danger);
	TestTrue(TEXT("Crit on a weak spot is a crit"), For({ true, true }).Color == EHudColor::Danger);
	TestEqual(TEXT("An X: 4 arms of Length pixels"), Rects(Zone).Num(), 4 * For(Zone).Length);
	TestEqual(TEXT("Crit: 4 more ticks"), Rects(Crit).Num(), 4 * For(Crit).Length + 4);
	TestEqual(TEXT("Full at once"), Alpha(0.f), 1.f);
	TestTrue(TEXT("Fading"), Alpha(Duration * 0.5f) > 0.f && Alpha(Duration * 0.5f) < 1.f);
	TestEqual(TEXT("Gone after Duration"), Alpha(Duration), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsHitMarkerReportTest, "TypicalShooter.Enemies.WeakSpots.HitMarkerReport", ShootingTest::Flags)
bool FEnemiesWeakSpotsHitMarkerReportTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesWeakSpotsHitMarkerTest;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesWeakSpotsTest::FScene S(F);
	if (!TestNotNull(TEXT("Head zone"), S.Head))
	{
		return false;
	}
	UHitMarkerComponent* Mine = SpawnShooter(F, 0.f);
	const UHitMarkerComponent* Other = SpawnShooter(F, 200.f);
	APawn* Shooter = Cast<APawn>(Mine->GetOwner());

	Fire(F, S.Enemy->GetActorLocation().Z, Shooter, false);
	TestTrue(TEXT("Body: a plain marker"), Mine->GetReceivedCount() == 1 && !Mine->GetLastMarker().bWeakSpot && !Mine->GetLastMarker().bCrit);
	Fire(F, S.Head->GetComponentLocation().Z, Shooter, false);
	TestTrue(TEXT("Head: a weak spot marker"), Mine->GetReceivedCount() == 2 && Mine->GetLastMarker().bWeakSpot);
	Fire(F, S.Enemy->GetActorLocation().Z, Shooter, true);
	TestTrue(TEXT("A crit shot: a crit marker"), Mine->GetReceivedCount() == 3 && Mine->GetLastMarker().bCrit);
	Fire(F, 500.f, Shooter, false);
	TestEqual(TEXT("A miss: no marker"), Mine->GetReceivedCount(), 3);
	TestEqual(TEXT("Only the shooter gets markers"), Other->GetReceivedCount(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesWeakSpotsHitMarkerCrosshairTest, "TypicalShooter.Enemies.WeakSpots.HitMarkerCrosshair", ShootingTest::Flags)
bool FEnemiesWeakSpotsHitMarkerCrosshairTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SPixelCrosshair> Crosshair = SNew(SPixelCrosshair);
	TestFalse(TEXT("Nothing at first"), Crosshair->GetActiveHitMarker(10.0).IsSet());
	Crosshair->ShowHitMarker({ true, false }, 10.0);
	const TOptional<FHitMarker> Shown = Crosshair->GetActiveHitMarker(10.1);
	TestTrue(TEXT("The weak spot marker is shown"), Shown.IsSet() && Shown->bWeakSpot);
	TestFalse(TEXT("Gone after the duration"), Crosshair->GetActiveHitMarker(10.0 + UCombatHudSettings::Get().HitMarkerTime + 0.01).IsSet());
	return true;
}

#endif
