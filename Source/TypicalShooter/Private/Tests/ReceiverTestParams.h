// Receiver bases and curses with fixed numbers for tests: the structs themselves are neutral, the game's values live in assets.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Curses/ReceiverCurse.h"
#include "Grenade/GrenadeTypes.h"
#include "Shield/ShieldTypes.h"

namespace ReceiverTestParams
{
	/** 900 cm/s away, 250 up; a shield block reaches 400 cm. */
	inline FKnockbackCurse Knockback()
	{
		FKnockbackCurse Curse;
		Curse.Speed = 900.f;
		Curse.Lift = 250.f;
		Curse.ShieldRadius = 400.f;
		return Curse;
	}

	/** Capacity 60 for 4 s, cooldown 8 s. */
	inline FShieldParams Shield()
	{
		FShieldParams Params;
		Params.Capacity = 60.f;
		Params.Duration = 4.f;
		Params.Cooldown = 8.f;
		return Params;
	}

	/** Thrown at 1500 cm/s, explodes after 1.5 s within 400 cm, cooldown 6 s. */
	inline FGrenadeParams Grenade()
	{
		FGrenadeParams Params;
		Params.ThrowSpeed = 1500.f;
		Params.FuseTime = 1.5f;
		Params.Radius = 400.f;
		Params.ThrowInterval = 0.2f;
		Params.Cooldown = 6.f;
		return Params;
	}
}

#endif
