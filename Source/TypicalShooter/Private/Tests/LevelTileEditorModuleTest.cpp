#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTileEditorModuleLoadedTest, "TypicalShooter.LevelTileEditor.ModuleLoaded",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTileEditorModuleLoadedTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The editor module of the game is loaded in the editor"),
		FModuleManager::Get().IsModuleLoaded(TEXT("TypicalShooterEditor")));
	return true;
}

#endif
