// Travel between the lobby and the run map (GameLoop R8, R9): the run seed rides in the travel URL's options.

#pragma once

#include "CoreMinimal.h"

namespace RunTravel
{
	/** URL option carrying the run seed: Lvl_Rooms?RunSeed=123. */
	inline const TCHAR* RunSeedOption = TEXT("RunSeed");

	/** The positive run seed in Options ("?RunSeed=123"); 0 when it is missing or not a positive number. */
	TYPICALSHOOTER_API int32 ParseRunSeed(const FString& Options);

	/** Travel URL of Map starting a run with RunSeed. */
	TYPICALSHOOTER_API FString MakeRunURL(const FString& Map, int32 RunSeed);
}
