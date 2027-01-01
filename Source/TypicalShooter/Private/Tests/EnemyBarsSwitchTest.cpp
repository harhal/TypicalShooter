// The bars over the enemies switched off in the menu stop being repainted, switched on they are back at once (push and stun R20d), not
// with the next hit. The view paints itself into a list of elements, without a screen.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBarsFixture.h"
#include "Widgets/SWindow.h"

namespace EnemyBarsSwitchTest
{
	/** As in a frame of the screen: what keeps the view painting runs here. */
	void PaintOnce(SEnemyBars& View)
	{
		FSlateApplication::Get().Tick(ESlateTickType::Widgets); // lets the timers run with the next paint
		const TSharedRef<SWindow> Window = SNew(SWindow);
		FSlateWindowElementList Elements(Window);
		const FVector2f Size(1000.f, 500.f);
		View.Paint(FPaintArgs(nullptr, Window->GetHittestGrid(), FVector2f::ZeroVector, FSlateApplication::Get().GetCurrentTime(), 0.f), FGeometry::MakeRoot(Size, FSlateLayoutTransform()),
			FSlateRect(0.f, 0.f, Size.X, Size.Y), Elements, 0, FWidgetStyle(), true);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsSwitchTest, "TypicalShooter.CombatHud.EnemyBars.SwitchedOnAtOnce", ShootingTest::Flags)
bool FEnemyBarsSwitchTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBarsSwitchTest;
	const EnemyBarsTest::FBarsSwitchedOn SwitchedOn;
	const ShootingTest::FWorldFixture F(true);
	const EnemyBarsTest::FHud Hud(*F.World);
	EnemiesTest::SpawnFloor(F);
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	F.Tick(0.1f);
	PaintOnce(*Hud.View);
	TestFalse(TEXT("Nothing to repaint without bars"), Hud.View->HasActiveTimers());

	Enemy->GetHealth()->Lose(0.25f * Enemy->GetHealth()->GetMaxHealth());
	PaintOnce(*Hud.View);
	TestTrue(TEXT("A wounded enemy: repainted every frame"), Hud.View->HasActiveTimers());

	UPlayerOptions::Get().SetShowsEnemyBars(false);
	PaintOnce(*Hud.View);
	PaintOnce(*Hud.View);
	TestFalse(TEXT("Switched off: no longer"), Hud.View->HasActiveTimers());

	UPlayerOptions::Get().SetShowsEnemyBars(true);
	TestTrue(TEXT("Switched on: again, without another hit"), Hud.View->HasActiveTimers());
	PaintOnce(*Hud.View);
	TestTrue(TEXT("... while the bars are shown"), Hud.View->FindShown(*Enemy) && Hud.View->HasActiveTimers());
	return true;
}

#endif
