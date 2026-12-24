// Tests for the lamp row component (StateIndicators R3, R4): lamps by state, palette colour, tick only while animated.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "StateIndicators/StateIndicatorSettings.h"
#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "StateIndicators/StateIndicatorComponent.h"
#include "UI/Style/HudStyle.h"

namespace StateIndicatorsComponentTest
{
	UStateIndicatorComponent* Spawn(UWorld& World)
	{
		AActor* Actor = World.SpawnActor<AActor>();
		UStateIndicatorComponent* Indicator = NewObject<UStateIndicatorComponent>(Actor);
		Actor->SetRootComponent(Indicator);
		Indicator->RegisterComponent();
		return Indicator;
	}

	int32 CountLit(const UStateIndicatorComponent& Indicator)
	{
		int32 Lit = 0;
		for (int32 Index = 0; Index < Indicator.GetVisibleLampCount(); ++Index)
		{
			Lit += Indicator.IsLampLit(Index) ? 1 : 0;
		}
		return Lit;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStateIndicatorsComponentTest, "TypicalShooter.StateIndicators.Component", ShootingTest::Flags)
bool FStateIndicatorsComponentTest::RunTest(const FString& Parameters)
{
	using namespace StateIndicatorsComponentTest;
	ShootingTest::FWorldFixture Fixture(true);
	UStateIndicatorComponent* Indicator = Spawn(*Fixture.World);

	TestEqual(TEXT("Hidden by default: no lamps shown"), Indicator->GetVisibleLampCount(), 0);

	Indicator->SetState(EStateIndicator::Working);
	TestEqual(TEXT("Working: three lamps"), Indicator->GetVisibleLampCount(), 3);
	TestEqual(TEXT("Working: all lit"), CountLit(*Indicator), 3);
	TestEqual(TEXT("Working: player colour from the HUD palette"), Indicator->GetLampColor(), HudStyle::Color(EHudColor::Player));
	TestFalse(TEXT("Working: no tick"), Indicator->IsComponentTickEnabled());
	const UStaticMeshComponent* First = Indicator->GetLamps().IsEmpty() ? nullptr : Indicator->GetLamps()[0].Get();
	TestTrue(TEXT("Lamps are visible meshes without collision"),
		First && First->IsVisible() && First->GetCollisionEnabled() == ECollisionEnabled::NoCollision);
	const UMaterialInstanceDynamic* Material = First ? Cast<UMaterialInstanceDynamic>(First->GetMaterial(0)) : nullptr;
	TestNotNull(TEXT("A lamp has its own dynamic material"), Material);

	Indicator->SetState(EStateIndicator::NoPower);
	TestEqual(TEXT("NoPower: one lit"), CountLit(*Indicator), 1);
	TestTrue(TEXT("NoPower: the middle one"), Indicator->IsLampLit(1));
	TestEqual(TEXT("NoPower: interactive colour"), Indicator->GetLampColor(), HudStyle::Color(EHudColor::Interactive));

	Indicator->SetState(EStateIndicator::Fight);
	TestTrue(TEXT("Fight: ticks while blinking"), Indicator->IsComponentTickEnabled());
	const int32 LitBefore = CountLit(*Indicator);
	Fixture.Tick(0.6f * GetDefault<UStateIndicatorSettings>()->FightInterval);
	TestNotEqual(TEXT("Fight: the row blinks over time"), CountLit(*Indicator), LitBefore);

	Indicator->SetState(EStateIndicator::Hidden);
	TestEqual(TEXT("Hidden again: no lamps shown"), Indicator->GetVisibleLampCount(), 0);
	TestFalse(TEXT("Hidden: no tick"), Indicator->IsComponentTickEnabled());
	TestEqual(TEXT("Lamp meshes are reused"), Indicator->GetLamps().Num(), 3);
	return true;
}

#endif
