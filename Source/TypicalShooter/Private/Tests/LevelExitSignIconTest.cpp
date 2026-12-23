// The exit sign shows the destination biome's icon (BiomeSettings R2): a pixel hologram beside the text sign, hidden for
// a biome without an icon and for the run's end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelExitTestContent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Texture2D.h"
#include "LevelGen/ExitHologramComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/Style/HudStyle.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenExitSignIconTest, "TypicalShooter.LevelGen.ExitSignIcon",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelGenExitSignIconTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture; // not playing: no Slate widget outliving the world
	ULevelBiome* Furnace = NewObject<ULevelBiome>();
	Furnace->DisplayName = FText::FromString(TEXT("Furnace"));
	FLevelParams Params;
	Params.Biome = Furnace;
	// A world that does not play runs only construction scripts: another destination = another exit.
	const UExitHologramComponent* BiomeIcon = LevelExitTest::GetBiomeIcon(*LevelExitTest::Spawn(*Fixture.World, Params));
	if (!TestNotNull(TEXT("The exit has a biome icon"), BiomeIcon))
	{
		return false;
	}
	TestFalse(TEXT("A biome without an icon: hidden"), BiomeIcon->IsVisible());

	Furnace->Icon = UTexture2D::CreateTransient(16, 16);
	ALevelExit* Exit = LevelExitTest::Spawn(*Fixture.World, Params);
	BiomeIcon = LevelExitTest::GetBiomeIcon(*Exit);
	TestTrue(TEXT("The biome's icon: shown"), BiomeIcon->IsVisible());
	TestTrue(TEXT("... that icon"), BiomeIcon->GetIcon() == Furnace->Icon);
	TestEqual(TEXT("... in the sign's colour"), BiomeIcon->GetColor(), HudStyle::Color(EHudColor::Interactive));
	const FVector Sign = LevelExitTest::GetSign(*Exit)->GetRelativeLocation();
	TestTrue(TEXT("... beside the text sign"), FMath::Abs(BiomeIcon->GetRelativeLocation().Y - Sign.Y) > 100.0
		&& FMath::Abs(BiomeIcon->GetRelativeLocation().Z - Sign.Z) < 150.0);
	TestTrue(TEXT("... not on the reward hologram"), BiomeIcon != LevelExitTest::GetHologram(*Exit));

	BiomeIcon = LevelExitTest::GetBiomeIcon(*LevelExitTest::Spawn(*Fixture.World));
	TestFalse(TEXT("The run's end: no biome, hidden"), BiomeIcon->IsVisible());
	return true;
}

#endif
