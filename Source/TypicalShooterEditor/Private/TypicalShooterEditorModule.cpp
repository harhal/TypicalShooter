#include "TypicalShooterEditorModule.h"

#include "BalanceLab/SBalanceLabWindow.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FTypicalShooterEditorModule, TypicalShooterEditor)

void FTypicalShooterEditorModule::StartupModule()
{
	if (!IsRunningCommandlet())
	{
		BalanceLabTab::Register();
	}
}

void FTypicalShooterEditorModule::ShutdownModule()
{
	BalanceLabTab::Unregister();
}
