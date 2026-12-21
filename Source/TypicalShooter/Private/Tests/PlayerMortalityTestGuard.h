// PIE tests that play fights on Lvl_Rooms but are not about the run's end keep the players immortal: call
// KeepPlayersImmortal() before FStartPIECommand and enqueue RestoreMortality() after FEndPlayMapCommand.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "GameLoop/RunSession.h"
#include "Tests/AutomationCommon.h"

namespace PlayerMortalityTestGuard
{
	inline void KeepPlayersImmortal() { URunSession::SetPlayersMortal(false); }

	inline void RestoreMortality()
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([]()
		{
			URunSession::SetPlayersMortal(true);
			return true;
		}));
	}
}

#endif
