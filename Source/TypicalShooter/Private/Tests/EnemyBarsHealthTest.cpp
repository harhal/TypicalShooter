// The health bar over an enemy (push and stun R19-R19b, R20c-R20f): comes with a hit, stays a while and fades, a trail shows what was
// lost, none over a boss and behind a wall, the player may switch the bars off.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBarsFixture.h"
#include "UI/CombatHud/EnemySight.h"
#include "UI/Slate/EnemyBarsShape.h"
#include "UI/Widget/EnemyBarsWidget.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsHealthTest, "TypicalShooter.CombatHud.EnemyBars.Health", ShootingTest::Flags)
bool FEnemyBarsHealthTest::RunTest(const FString& Parameters)
{
	const FEnemyBarsLook& Look = EnemyBarsTest::Look();
	const EnemyBarsTest::FBarsSwitchedOn SwitchedOn;
	const ShootingTest::FWorldFixture F(true);
	const EnemyBarsTest::FHud Hud(*F.World);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	const AEnemyCharacter* Other = EnemiesTest::SpawnEnemy(F, FVector(1000.0, 0.0, 0.0));
	F.Tick(0.1f);
	const auto Shown = [&Hud, Enemy]() { return Hud.View->FindShown(*Enemy); };
	const auto Now = [&F]() { return ServerClock::Now(F.World); };
	TestNull(TEXT("An untouched enemy has no bars"), Shown());

	UHealthComponent* Health = Enemy->GetHealth();
	Health->Lose(0.25f * Health->GetMaxHealth());
	if (!TestNotNull(TEXT("A wounded one has"), Shown()))
	{
		return false;
	}
	TestEqual(TEXT("The bar shows the health left"), Shown()->GetHealth(), 0.75f, 0.01f);
	TestEqual(TEXT("... the trail what was lost"), Shown()->GetTrail(Now(), Look), 1.f, 0.01f);
	TestNull(TEXT("Its neighbour still has none"), Hud.View->FindShown(*Other));
	F.Tick(Look.TrailHoldTime + 0.5f * Look.TrailCatchUpTime);
	const float Halfway = Shown()->GetTrail(Now(), Look);
	TestTrue(FString::Printf(TEXT("The trail waits, then melts (%.2f)"), Halfway), Halfway > 0.78f && Halfway < 0.97f);
	F.Tick(Look.TrailCatchUpTime);
	TestEqual(TEXT("... down to the health"), Shown()->GetTrail(Now(), Look), 0.75f, 0.001f);

	F.Tick(Look.ShownTime - Look.TrailHoldTime - 1.5f * Look.TrailCatchUpTime - 0.2f);
	TestNotNull(TEXT("Shown till the time is up"), Shown());
	Health->Lose(0.01f * Health->GetMaxHealth());
	F.Tick(Look.ShownTime - 0.2f);
	TestNotNull(TEXT("A new hit keeps the bars"), Shown());
	F.Tick(0.2f + Look.FadeTime + 0.1f);
	TestNull(TEXT("Then they are gone"), Shown());

	Health->Lose(0.1f * Health->GetMaxHealth());
	UPlayerOptions::Get().SetShowsEnemyBars(false);
	TestNull(TEXT("The player has switched the bars off"), Shown());
	UPlayerOptions::Get().SetShowsEnemyBars(true);
	TestNotNull(TEXT("... and on"), Shown());
	Health->Lose(Health->GetMaxHealth());
	TestNull(TEXT("A dead one has none"), Shown());

	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (TestNotNull(TEXT("The boss"), Boss))
	{
		F.Tick(0.1f);
		Boss->GetHealth()->Lose(10.f);
		TestNull(TEXT("A boss has none: his bar is at the top of the screen"), Hud.View->FindShown(*Boss));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsSizeTest, "TypicalShooter.CombatHud.EnemyBars.WholePixels", ShootingTest::Flags)
bool FEnemyBarsSizeTest::RunTest(const FString& Parameters)
{
	const FEnemyBarsLook& Look = EnemyBarsTest::Look();
	TestTrue(TEXT("The settings have sizes and times"), Look.HealthSize.GetMin() > 0 && Look.MinThickness > 0 && Look.FullSizeDistance > 0.f && Look.MinScale > 0.f
		&& Look.ShownTime > 0.f && Look.TrailHoldTime > 0.f && Look.SightInterval > 0.f);
	TestEqual(TEXT("Full size near by"), EnemyBarsShape::GetSize(Look.HealthSize, 0.5f * Look.FullSizeDistance, Look), Look.HealthSize);
	TestTrue(TEXT("Smaller far away"), EnemyBarsShape::GetSize(Look.HealthSize, 2.f * Look.FullSizeDistance, Look).X < Look.HealthSize.X);
	TestTrue(TEXT("... but never thinner than allowed"), EnemyBarsShape::GetSize(Look.HealthSize, 100.f * Look.FullSizeDistance, Look).Y >= Look.MinThickness);

	FEnemyBars Bars;
	Bars.SetHealth({ 100.f, 100.f }, 0.0, Look);
	TestTrue(TEXT("Nothing is painted over an untouched one"), EnemyBarsShape::Make(Bars, 0.0, FVector2D(100.0, 100.0), 500.f, Look).IsEmpty());
	Bars.SetHealth({ 33.f, 100.f }, 0.0, Look);
	const TArray<FHudPaintRect> Rects = EnemyBarsShape::Make(Bars, 0.0, FVector2D(300.4, 200.7), 1.7f * Look.FullSizeDistance, Look);
	TestTrue(TEXT("The frame and the back of both, the trail and the health"), Rects.Num() == 6);
	for (const FHudPaintRect& Each : Rects)
	{
		const FVector4f Edges(Each.Rect.Left, Each.Rect.Top, Each.Rect.Right, Each.Rect.Bottom);
		TestTrue(TEXT("Lies on whole pixels ") + Each.Rect.ToString(), Edges.Equals(FVector4f(FMath::RoundToFloat(Edges.X), FMath::RoundToFloat(Edges.Y), FMath::RoundToFloat(Edges.Z), FMath::RoundToFloat(Edges.W)), 0.f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsSightTest, "TypicalShooter.CombatHud.EnemyBars.HiddenByWalls", ShootingTest::Flags)
bool FEnemyBarsSightTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(1000.0, 0.0, 0.0));
	EnemiesTest::SpawnEnemy(F, FVector(500.0, 0.0, 0.0));
	const FVector Eye(0.0, 0.0, 100.0);
	const float Interval = 0.1f;
	FEnemySight Sight;
	TestTrue(TEXT("Seen past another enemy"), Sight.Sees(Eye, nullptr, *Enemy, 0.0, Interval));
	AActor* Wall = EnemiesTest::SpawnFloor(F, FVector(10.0, 500.0, 500.0));
	Wall->SetActorLocation(FVector(750.0, 0.0, 0.0));
	TestTrue(TEXT("It is not asked at every moment"), Sight.Sees(Eye, nullptr, *Enemy, 0.5 * Interval, Interval));
	TestFalse(TEXT("Hidden by a wall"), Sight.Sees(Eye, nullptr, *Enemy, 1.5 * Interval, Interval));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsInHudTest, "TypicalShooter.CombatHud.EnemyBars.InHud", ShootingTest::Flags)
bool FEnemyBarsInHudTest::RunTest(const FString& Parameters)
{
	const UWidgetBlueprintGeneratedClass* Hud = LoadObject<UWidgetBlueprintGeneratedClass>(nullptr, TEXT("/Game/UI/Widgets/Common/Common/Common/BP_HUD.BP_HUD_C"));
	if (TestNotNull(TEXT("BP_HUD"), Hud))
	{
		bool bFound = false;
		Hud->GetWidgetTreeArchetype()->ForEachWidget([&bFound](const UWidget* Widget) { bFound |= Widget->IsA<UEnemyBarsWidget>(); });
		TestTrue(TEXT("BP_HUD has the bars over the enemies"), bFound);
	}
	return true;
}

#endif
