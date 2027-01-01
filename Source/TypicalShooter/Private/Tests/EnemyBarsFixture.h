// A view of the bars over the enemies of a world, for the tests of TypicalShooter.CombatHud.EnemyBars.*.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "PlayerOptions/PlayerOptions.h"
#include "ServerClock.h"
#include "UI/CombatHud/CombatHudSettings.h"
#include "UI/CombatHud/EnemyBarsSubsystem.h"
#include "UI/CombatHud/EnemyBars_Presenter.h"
#include "UI/Slate/EnemyBarsLayer.h"
#include "UObject/StrongObjectPtr.h"

namespace EnemyBarsTest
{
	inline const FEnemyBarsLook& Look() { return UCombatHudSettings::Get().EnemyBars; }

	/** Whatever the player of this machine has chosen; their choice is back afterwards. */
	struct FBarsSwitchedOn
	{
		FBarsSwitchedOn() { UPlayerOptions::Get().SetShowsEnemyBars(true); }
		~FBarsSwitchedOn() { UPlayerOptions::Get().SetShowsEnemyBars(bBefore); }
		const bool bBefore = UPlayerOptions::Get().ShowsEnemyBars();
	};

	/** The view and the presenter of the HUD, without a screen. */
	struct FHud
	{
		TSharedPtr<SEnemyBars> View;
		TStrongObjectPtr<UEnemyBars_Presenter> Presenter{NewObject<UEnemyBars_Presenter>()};

		explicit FHud(const UWorld& World)
		{
			View = SNew(SEnemyBars)
				.Now_Lambda([&World] { return ServerClock::Now(&World); })
				.IsEnabledByPlayer_Lambda([] { return UPlayerOptions::Get().ShowsEnemyBars(); });
			Presenter->SetView(View);
			Presenter->SetModel(World.GetSubsystem<UEnemyBarsSubsystem>());
		}
	};
}

#endif
