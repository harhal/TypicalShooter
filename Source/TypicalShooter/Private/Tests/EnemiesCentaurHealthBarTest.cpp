// The boss's health bar (BossCentaur R27): shown from the moment he appears until he dies, with his name and a notch per phase
// that goes out once the phase begins.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "UI/CombatHud/BossHealth_Presenter.h"
#include "UI/CombatHud/BossStatusSubsystem.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/Slate/BossHealthBar.h"
#include "UI/Widget/BossHealthWidget.h"
#include "UObject/StrongObjectPtr.h"

namespace EnemiesCentaurHealthBarTest
{
	struct FBar
	{
		TSharedRef<SBossHealthBar> View = SNew(SBossHealthBar);
		TStrongObjectPtr<UBossHealth_Presenter> Presenter{NewObject<UBossHealth_Presenter>()};

		explicit FBar(const UWorld& World)
		{
			Presenter->SetView(View);
			Presenter->SetModel(World.GetSubsystem<UBossStatusSubsystem>());
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurHealthBarFollowsTest, "TypicalShooter.Enemies.Centaur.HealthBar.FromStartToDeath", ShootingTest::Flags)
bool FEnemiesCentaurHealthBarFollowsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurHealthBarTest;
	const ShootingTest::FWorldFixture F(true);
	const FBar Bar(*F.World);
	TestFalse(TEXT("No boss: nothing"), Bar.View->IsShown());

	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.1f);
	UHealthComponent* Health = Boss->GetHealth();
	TestTrue(TEXT("There he is: shown, full"), Bar.View->IsShown() && Bar.View->GetFraction() == 1.f);
	TestFalse(TEXT("With his name"), Bar.View->GetName().IsEmpty());
	TestTrue(TEXT("Every player hears of him, however far"), Boss->bAlwaysRelevant);

	Health->Lose(0.1f * Health->GetMaxHealth());
	TestEqual(TEXT("It falls with his health"), Bar.View->GetFraction(), 0.9f, 0.01f);
	const FBar Late(*F.World);
	TestTrue(TEXT("A HUD made in the middle of the fight shows it at once"), Late.View->IsShown() && Late.View->GetFraction() == Bar.View->GetFraction());

	Health->Lose(2.f * Health->GetMaxHealth());
	TestFalse(TEXT("Dead: gone"), Bar.View->IsShown());
	Boss->Destroy();
	CentaurTest::Spawn(F, false)->Destroy();
	TestFalse(TEXT("Gone with a boss who left alive"), Bar.View->IsShown());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurHealthBarNotchesTest, "TypicalShooter.Enemies.Centaur.HealthBar.NotchPerPhase", ShootingTest::Flags)
bool FEnemiesCentaurHealthBarNotchesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurHealthBarTest;
	const ShootingTest::FWorldFixture F(true);
	const FBar Bar(*F.World);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.1f);
	const TArray<FEnemyPhase>& Later = Boss->GetPhases()->Later;
	const TArray<float> Notches = Bar.View->GetNotches();
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	if (!TestTrue(TEXT("A notch per phase after the first"), !Later.IsEmpty() && Notches.Num() == Later.Num()))
	{
		return false;
	}
	for (int32 Index = 0; Index < Later.Num(); ++Index)
	{
		TestEqual(TEXT("Its middle is where the phase begins"), Notches[Index] + 0.5f * Settings.BossNotchWidth, Later[Index].HealthShare * static_cast<float>(Settings.BossBarSize.X), 1.f);
	}
	const FLinearColor Ahead = Bar.View->GetNotchColor(0);
	TestEqual(TEXT("All of them ahead"), Bar.View->GetNotchColor(Later.Num() - 1), Ahead);
	UHealthComponent* Health = Boss->GetHealth();
	Health->Lose(Health->GetMaxHealth() * (1.f - Later[0].HealthShare) + 1.f);
	TestNotEqual(TEXT("The begun phase's notch went out"), Bar.View->GetNotchColor(0), Ahead);
	TestEqual(TEXT("The next one is still lit"), Bar.View->GetNotchColor(1), Ahead);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurHealthBarHudTest, "TypicalShooter.Enemies.Centaur.HealthBar.InHud", ShootingTest::Flags)
bool FEnemiesCentaurHealthBarHudTest::RunTest(const FString& Parameters)
{
	const UCombatHudSettings& Settings = UCombatHudSettings::Get();
	TestTrue(TEXT("The settings have its sizes"), Settings.BossBarSize.GetMin() > 0.0 && Settings.BossNotchWidth > 0.f);
	const UWidgetBlueprintGeneratedClass* Hud = LoadObject<UWidgetBlueprintGeneratedClass>(nullptr,
		TEXT("/Game/UI/Widgets/Common/Common/Common/BP_HUD.BP_HUD_C"));
	if (TestNotNull(TEXT("BP_HUD"), Hud))
	{
		bool bFound = false;
		Hud->GetWidgetTreeArchetype()->ForEachWidget([&bFound](const UWidget* Widget) { bFound |= Widget->IsA<UBossHealthWidget>(); });
		TestTrue(TEXT("BP_HUD shows the boss"), bFound);
	}
	return true;
}

#endif
