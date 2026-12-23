// Tests for the exit hologram (LevelGeneration R16): a pixel hologram with the reward icon over the exit door, in the
// destination biome's colour; hidden while the next level names no reward icon.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelExitTestContent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Texture2D.h"
#include "LevelGen/ExitHologramComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "UI/Widget/ExitHologramWidget.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/Style/HudStyle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenExitHologramTest, "TypicalShooter.LevelGen.Exit.Hologram",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelGenExitHologramTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture; // not playing: the component makes no Slate widget that could outlive the world
	ULevelBiome* Furnace = NewObject<ULevelBiome>();
	Furnace->DisplayName = FText::FromString(TEXT("Furnace"));
	UTexture2D* Icon = UTexture2D::CreateTransient(16, 16);

	FLevelParams Params;
	Params.Biome = Furnace;
	// A world that does not play runs only construction scripts: another destination = another exit.
	const UExitHologramComponent* Hologram = LevelExitTest::GetHologram(*LevelExitTest::Spawn(*Fixture.World, Params));
	if (!TestNotNull(TEXT("The exit has a hologram"), Hologram))
	{
		return false;
	}
	TestFalse(TEXT("No reward icon: hidden"), Hologram->IsVisible());
	TestNull(TEXT("No reward icon: no widget yet"), Hologram->GetWidgetClass().Get());

	Params.RewardIcon = Icon;
	ALevelExit* Exit = LevelExitTest::Spawn(*Fixture.World, Params);
	Hologram = LevelExitTest::GetHologram(*Exit);
	TestTrue(TEXT("Reward icon: shown"), Hologram->IsVisible());
	TestTrue(TEXT("Draws the hologram widget"), Hologram->GetWidgetClass() == UExitHologramWidget::StaticClass());
	TestTrue(TEXT("Shows the reward icon"), Hologram->GetIcon() == Icon);
	TestEqual(TEXT("The sign's colour"), Hologram->GetColor(), HudStyle::Color(EHudColor::Interactive));
	TestTrue(TEXT("Above the text sign"), Hologram->GetRelativeLocation().Z > LevelExitTest::GetSign(*Exit)->GetRelativeLocation().Z);
	TestTrue(TEXT("Faces into the level (-X)"), FMath::IsNearlyEqual(FMath::Abs(FRotator::NormalizeAxis(Hologram->GetRelativeRotation().Yaw)), 180.0, 0.1));

	UExitHologramWidget* Widget = CreateWidget<UExitHologramWidget>(Fixture.World, UExitHologramWidget::StaticClass());
	Widget->SetContent(Icon, FLinearColor::Red);
	{
		const TSharedRef<SWidget> Built = Widget->TakeWidget();
		TestTrue(TEXT("The widget builds"), Built != SNullWidget::NullWidget);
	}
	TestTrue(TEXT("The widget keeps the icon"), Widget->GetIcon() == Icon);
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
