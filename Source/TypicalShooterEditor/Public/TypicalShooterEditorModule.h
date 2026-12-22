#pragma once

#include "Modules/ModuleInterface.h"

/** Editor-only tools of the game (asset editors of level tiles, sets and styles, the balance lab). */
class FTypicalShooterEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
