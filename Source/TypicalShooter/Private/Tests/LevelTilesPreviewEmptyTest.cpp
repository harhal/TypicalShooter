// A preview is built as soon as it appears, before the editor gives it a tile set: nothing to show is not a problem yet.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "Misc/OutputDeviceRedirector.h"

namespace LevelTilesPreviewEmptyTest
{
	struct FWarnings : FOutputDevice
	{
		int32 Num = 0;

		virtual void Serialize(const TCHAR* Message, const ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			Num += Verbosity == ELogVerbosity::Warning && Category == TEXT("LogTypicalShooter") ? 1 : 0;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPreviewEmptyTest, "TypicalShooter.LevelTiles.StylePreviewWithoutSetIsQuiet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesPreviewEmptyTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture;
	LevelTilesPreviewEmptyTest::FWarnings Warnings;
	GLog->AddOutputDevice(&Warnings);
	ALevelStylePreview* Preview = Fixture.World->SpawnActor<ALevelStylePreview>();
	Preview->Rebuild();
	GLog->FlushThreadedLogs();
	GLog->RemoveOutputDevice(&Warnings);
	TestEqual(TEXT("No pieces"), Preview->GetPieces().Num(), 0);
	TestEqual(TEXT("No warnings"), Warnings.Num, 0);
	return true;
}

#endif
