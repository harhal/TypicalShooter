#include "LevelGen/Rooms/Puzzles/ArenaPuzzleSettings.h"

namespace ArenaPuzzleSettingsDefaults
{
	FArenaPuzzleChances MakeChances(const float Wave, const float Boss)
	{
		using K = EArenaPuzzleKind;
		FArenaPuzzleChances Chances;
		Chances.Kinds = {
			{ K::PressButton, 3.f }, { K::DestroyObject, 3.f }, { K::HitTarget, 3.f }, { K::PressAllButtons, 2.f },
			{ K::DestroyAllObjects, 1.5f }, { K::HitAllTargetsTimed, 1.5f }, { K::PressAllButtonsTimed, 1.f },
			{ K::PowerMechanisms, 1.5f },
		};
		Chances.WaveChance = Wave;
		Chances.BossChance = Boss;
		return Chances;
	}
}

UArenaPuzzleSettings::UArenaPuzzleSettings()
{
	Roll.UpgradedReward = ArenaPuzzleSettingsDefaults::MakeChances(0.3f, 0.1f);
	Roll.SecretRoom = ArenaPuzzleSettingsDefaults::MakeChances(0.3f, 0.15f);
	Roll.BonusElevator = ArenaPuzzleSettingsDefaults::MakeChances(0.3f, 0.f);
}
