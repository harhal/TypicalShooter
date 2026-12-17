// Tests for level exits and level seeds: the exit sign names the next level, seeds are stable and never 0.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/TextRenderComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "UI/Style/HudStyle.h"
#include "LevelGen/LevelSeeds.h"
#include "Tests/ShootingTestFixture.h"

namespace LevelExitTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelBiome* MakeBiome(const FString& Name)
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		Biome->DisplayName = FText::FromString(Name);
		return Biome;
	}

	FLevelParams MakeParams(const ULevelBiome* Biome, const FString& Reward)
	{
		FLevelParams Params;
		Params.Biome = Biome;
		Params.RewardName = FText::FromString(Reward);
		return Params;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelExitSignTest, "TypicalShooter.LevelGen.Exit.Sign", LevelExitTest::Flags)
bool FLevelExitSignTest::RunTest(const FString& Parameters)
{
	using namespace LevelExitTest;
	const ShootingTest::FWorldFixture Fixture(true);
	ULevelBiome* Furnace = MakeBiome(TEXT("Furnace"));

	ALevelExit* Exit = Fixture.World->SpawnActorDeferred<ALevelExit>(ALevelExit::StaticClass(), FTransform::Identity);
	Exit->SetNextParams(MakeParams(Furnace, TEXT("Weapons")));
	Exit->FinishSpawning(FTransform::Identity);

	const UTextRenderComponent* Sign = Exit->GetSign();
	if (!TestNotNull(TEXT("The exit has a sign"), Sign))
	{
		return false;
	}
	const FString Text = Sign->Text.ToString();
	TestTrue(TEXT("The sign names the destination biome"), Text.Contains(TEXT("Furnace")));
	TestTrue(TEXT("The sign names the reward"), Text.Contains(TEXT("Weapons")));
	TestTrue(TEXT("The interactive HUD colour (the biome icon comes later, BiomeSettings R2)"),
		Sign->TextRenderColor == HudStyle::Color(EHudColor::Interactive).ToFColor(true));
	TestTrue(TEXT("Visible"), Sign->IsVisible() && !Sign->bHiddenInGame);
	TestTrue(TEXT("Hangs above the door"), Sign->GetRelativeLocation().Z > Exit->DoorSize.Y);
	TestTrue(TEXT("Faces into the level (-X)"), FMath::IsNearlyEqual(FMath::Abs(FRotator::NormalizeAxis(Sign->GetRelativeRotation().Yaw)), 180.0, 0.1));

	Exit->GetStates()->SetNeedsPower(true);
	TestNotEqual(TEXT("The sign shows that the exit has no power"), Sign->Text.ToString(), Text);

	Exit->SetNextParams(MakeParams(MakeBiome(TEXT("Archive")), TEXT("Armor")));
	TestTrue(TEXT("New parameters update the sign"), Sign->Text.ToString().Contains(TEXT("Archive")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelSeedsTest, "TypicalShooter.LevelGen.Seeds", LevelExitTest::Flags)
bool FLevelSeedsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Level seed is stable"), LevelSeeds::MakeLevelSeed(7, 2, 1), LevelSeeds::MakeLevelSeed(7, 2, 1));
	TestNotEqual(TEXT("Exits lead to different seeds"), LevelSeeds::MakeLevelSeed(7, 2, 0), LevelSeeds::MakeLevelSeed(7, 2, 1));
	TestNotEqual(TEXT("Levels have different seeds"), LevelSeeds::MakeLevelSeed(7, 1, 0), LevelSeeds::MakeLevelSeed(7, 2, 0));
	TestNotEqual(TEXT("Containers have different seeds"), LevelSeeds::MakeContainerSeed(5, 0), LevelSeeds::MakeContainerSeed(5, 1));
	for (int32 Seed = -3; Seed <= 3; ++Seed)
	{
		TestTrue(TEXT("Seeds are positive"), LevelSeeds::MakeLevelSeed(Seed, 0, 0) > 0 && LevelSeeds::MakeContainerSeed(Seed, 0) > 0);
	}
	return true;
}

#endif
