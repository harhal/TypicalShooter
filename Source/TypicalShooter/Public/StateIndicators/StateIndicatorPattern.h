// What the lamp row of a level object shows (StateIndicators R1-R3): three lamps whose colour (HUD palette) and pattern
// tell whether the object works and, if not, why. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleLamps.h"
#include "UI/Style/HudStyleSettings.h"
#include "StateIndicatorPattern.generated.h"

UENUM(BlueprintType)
enum class EStateIndicator : uint8
{
	/** No lamps. */
	Hidden,
	/** Usable: all lamps on. */
	Working,
	/** Locked by a fight: all lamps blink. */
	Fight,
	/** Needs a resource (a soul, batteries, payment): the middle lamp on. */
	NoPower,
	/** Out of order: the outer lamps on, glitching now and then. */
	Broken,
	/** Usable and used, waits for the other players: all lamps blink (TileStates R19). */
	Waiting,
};

namespace StateIndicatorPattern
{
	constexpr int32 LampCount = 3;
	/** Blink interval of a Fight / Waiting row. */
	constexpr float FightInterval = 0.5f;
	/** A Broken row goes dark for GlitchLength at the start of every GlitchPeriod. */
	constexpr float GlitchPeriod = 3.f;
	constexpr float GlitchLength = 0.15f;

	/** One state per lamp; empty when Hidden. */
	TYPICALSHOOTER_API TArray<EArenaLampState> GetLamps(EStateIndicator State);
	/** Palette colour of the lit lamps. */
	TYPICALSHOOTER_API EHudColor GetColor(EStateIndicator State);
	/** Whether lamp Index of State is lit at Time (blinking, glitches). */
	TYPICALSHOOTER_API bool IsLit(EStateIndicator State, int32 Index, float Time);
	/** Whether the row changes over time (needs a tick). */
	TYPICALSHOOTER_API bool IsAnimated(EStateIndicator State);
}
