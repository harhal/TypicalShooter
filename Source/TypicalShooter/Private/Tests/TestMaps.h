// Maps of the PIE tests (Docs/Testing.md). Every PIE test loads the map it plays on itself (TestMaps::StartPIE), never
// relies on whatever map is open and never restores one afterwards. Lvl_TestSandbox belongs to the tests: two items
// containers with test items, three target dummies, the enemy wave spawner, cover; Lvl_FirstPerson stays free for hand
// editing.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"

namespace TestMaps
{
	inline const TCHAR* Sandbox = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_TestSandbox");
	inline const TCHAR* Rooms = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");
	inline const TCHAR* Lobby = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Lobby");
	inline const TCHAR* TileWorkshop = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_TileWorkshop");

	/** Object path of a map package ("/Game/.../Lvl_X.Lvl_X"), for LoadObject<UWorld>. */
	inline FString ObjectPath(const TCHAR* Map)
	{
		return FString::Printf(TEXT("%s.%s"), Map, *FPackageName::GetShortName(Map));
	}

	/** Queues loading Map in the editor and starting PIE on it. */
	inline void StartPIE(const TCHAR* Map, const bool bSimulateInEditor = false)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(Map));
		ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(bSimulateInEditor));
	}
}

#endif
