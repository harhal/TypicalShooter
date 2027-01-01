// The stun bar under an enemy's health, and under the boss's (push and stun R19c-R20a, R20c): fills dimly and keeps its peak, bright
// and emptying while stunned, blinks before the end, striped while guarded; a push the boss resists makes it glint.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Push/Push.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyBarsFixture.h"
#include "UI/CombatHud/BossHealth_Presenter.h"
#include "UI/CombatHud/BossStatusSubsystem.h"
#include "UI/Slate/BossHealthBar.h"
#include "UI/Slate/EnemyBarsShape.h"
#include "UI/Style/HudStyle.h"

namespace EnemyBarsStunTest
{
	const FIntPoint Size(100, 4);

	/** How wide what is painted in Color is, of Size.X pixels. */
	int32 CountPixels(const FHudStun& Stun, const double Now, const EHudColor Color)
	{
		int32 Pixels = 0;
		for (const FHudPaintRect& Each : EnemyBarsShape::MakeStun(Stun, Now, FIntPoint::ZeroValue, Size, 1.f, EnemyBarsTest::Look()))
		{
			Pixels += Each.Color.Equals(HudStyle::Color(Color)) ? FMath::RoundToInt32(Each.Rect.GetSize().X) : 0;
		}
		return Pixels;
	}

	FPush MakeStun(const float Stun)
	{
		FPush Push;
		Push.Stun = Stun;
		return Push;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsStunTest, "TypicalShooter.CombatHud.EnemyBars.Stun", ShootingTest::Flags)
bool FEnemyBarsStunTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBarsStunTest;
	const FEnemyBarsLook& Look = EnemyBarsTest::Look();
	const EnemyBarsTest::FBarsSwitchedOn SwitchedOn;
	const ShootingTest::FWorldFixture F(true);
	const EnemyBarsTest::FHud Hud(*F.World);
	EnemiesTest::SpawnFloor(F);
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	FPushableSettings& Type = Enemy->GetPushable()->Settings;
	Type.StunResistance = 0.2f;
	Type.StunThreshold = 400.f;
	Type.StunDuration = 2.f;
	F.Tick(0.1f);
	const auto Shown = [&Hud, Enemy]() { return Hud.View->FindShown(*Enemy); };
	const auto Now = [&F]() { return ServerClock::Now(F.World); };
	const auto Painted = [&Shown, &Now](const EHudColor Color) { return CountPixels(Shown()->GetStun(), Now(), Color); };

	UPushableComponent* Pushable = Enemy->GetPushable();
	const FPushRules& Rules = GetDefault<UPushSettings>()->Rules;
	Pushable->Take(MakeStun(0.6f * Type.StunThreshold / (1.f - Type.StunResistance)));
	if (!TestNotNull(TEXT("A stun hit alone brings the bars"), Shown()))
	{
		return false;
	}
	TestEqual(TEXT("It has built up by the hit"), Shown()->GetStun().GetBuildup(Now()), 0.6f, 0.01f);
	TestTrue(TEXT("... in a dim colour, nothing bright"), Painted(Look.BuildupColor) >= 60 && Painted(Look.StunnedColor) == 0);
	F.Tick(0.3f * Rules.StunFadeTime);
	TestEqual(TEXT("It fades by itself"), Shown()->GetStun().GetBuildup(Now()), 0.3f, 0.03f);
	TestEqual(TEXT("... and the notch keeps the peak"), Shown()->GetStun().Peak, 0.6f, 0.01f);

	Pushable->Take(MakeStun(2.f * Type.StunThreshold / (1.f - Type.StunResistance)));
	TestTrue(TEXT("Stunned: bright and full"), Painted(Look.StunnedColor) == Size.X && Painted(Look.BuildupColor) == 0);
	F.Tick(0.5f * Type.StunDuration);
	TestEqual(TEXT("It empties as the time of the stun"), static_cast<float>(Painted(Look.StunnedColor)), 50.f, 3.f);

	F.Tick(0.5f * Type.StunDuration - Look.BlinkTime - 0.05f);
	TestTrue(TEXT("Lit till the blinking"), Shown()->GetStun().IsLit(Now(), Look));
	int32 Changes = 0;
	for (bool bLit = true; Shown()->GetStun().IsStunned(Now()); F.Tick(0.01f, 0.01f))
	{
		const bool bLitNow = Shown()->GetStun().IsLit(Now(), Look);
		Changes += bLitNow != bLit ? 1 : 0;
		bLit = bLitNow;
	}
	TestTrue(FString::Printf(TEXT("It blinks before the end (%d)"), Changes), Changes >= 4);

	Pushable->Take(MakeStun(Type.StunThreshold));
	TestTrue(TEXT("Guarded: striped, nothing builds up"), Painted(Look.BuildupColor) > Size.X / 3 && Painted(Look.BuildupColor) < 2 * Size.X / 3
		&& Shown()->GetStun().GetBuildup(Now()) == 0.f);
	F.Tick(Rules.StunGuardTime + 0.05f);
	TestTrue(TEXT("The guard is over: an empty bar"), Shown() && Painted(Look.BuildupColor) == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsStunStaysTest, "TypicalShooter.CombatHud.EnemyBars.StayWhileStunned", ShootingTest::Flags)
bool FEnemyBarsStunStaysTest::RunTest(const FString& Parameters)
{
	const FEnemyBarsLook& Look = EnemyBarsTest::Look();
	FEnemyBars Bars;
	Bars.SetHealth({ 100.f, 100.f }, 0.0, Look);
	FHudStun Stun;
	Stun.TouchTime = 0.0;
	Stun.StunStart = 0.0;
	Stun.StunEnd = 2.0 * Look.ShownTime;
	Stun.GuardEnd = 3.0 * Look.ShownTime;
	Bars.SetStun(Stun);
	TestEqual(TEXT("Stunned for longer than bars are shown"), Bars.GetOpacity(1.9 * Look.ShownTime, Look), 1.f);
	TestEqual(TEXT("Guarded"), Bars.GetOpacity(2.9 * Look.ShownTime, Look), 1.f);
	TestEqual(TEXT("Afterwards they are gone"), Bars.GetOpacity(3.0 * Look.ShownTime + Look.FadeTime, Look), 0.f);
	Bars.SetHealth({ 0.f, 100.f }, 1.0, Look);
	TestEqual(TEXT("None over a dead one"), Bars.GetOpacity(1.0, Look), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemyBarsBossStunTest, "TypicalShooter.CombatHud.EnemyBars.BossStun", ShootingTest::Flags)
bool FEnemyBarsBossStunTest::RunTest(const FString& Parameters)
{
	using namespace EnemyBarsStunTest;
	const FEnemyBarsLook& Look = EnemyBarsTest::Look();
	const ShootingTest::FWorldFixture F(true);
	const TSharedRef<SBossHealthBar> View = SNew(SBossHealthBar).Now_Lambda([&F] { return ServerClock::Now(F.World); });
	const TStrongObjectPtr<UBossHealth_Presenter> Presenter(NewObject<UBossHealth_Presenter>());
	Presenter->SetView(View);
	Presenter->SetModel(F.World->GetSubsystem<UBossStatusSubsystem>());
	const AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.1f);
	UPushableComponent* Pushable = Boss->GetPushable();
	FPush Push;
	Push.Strength = Pushable->Settings.StunThreshold;
	Push.Direction = FVector::ForwardVector;
	Pushable->Take(Push);
	const auto Now = [&F]() { return ServerClock::Now(F.World); };
	TestTrue(TEXT("A push he resists: a glint, nothing builds up"), View->GetStun().IsGlinting(Now(), Look) && View->GetStun().GetBuildup(Now()) == 0.f);
	TestTrue(TEXT("... the frame is lit"), CountPixels(View->GetStun(), Now(), Look.GlintColor) > 0);
	F.Tick(Look.GlintTime + 0.05f);
	TestFalse(TEXT("... for a moment"), View->GetStun().IsGlinting(Now(), Look));
	Pushable->Take(MakeStun(0.5f * Pushable->Settings.StunThreshold / (1.f - Pushable->Settings.StunResistance)));
	TestEqual(TEXT("Stun builds up under his health"), View->GetStun().GetBuildup(Now()), 0.5f, 0.02f);
	TestTrue(TEXT("Stunned"), Pushable->StunAtOnce() && View->GetStun().IsStunned(Now()));
	TestTrue(TEXT("The settings have its size"), UCombatHudSettings::Get().BossStunThickness > 0.f);
	return true;
}

#endif
