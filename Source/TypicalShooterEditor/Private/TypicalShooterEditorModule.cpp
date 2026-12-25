#include "TypicalShooterEditorModule.h"

#include "BalanceLab/BalanceLabTab.h"
#include "LevelTileEditor/LevelTileBlueprintEditor.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FTypicalShooterEditorModule, TypicalShooterEditor)

void FTypicalShooterEditorModule::StartupModule()
{
	if (!IsRunningCommandlet())
	{
		BalanceLabTab::Register();
		LevelTileBlueprintEditor::Register();
	}
}

void FTypicalShooterEditorModule::ShutdownModule()
{
	LevelTileBlueprintEditor::Unregister();
	BalanceLabTab::Unregister();
}
