// Which ally the buffer links (enemy tactics R17), pure: among the allies it can reach (in LinkRadius, a free line of
// sight), the one holding the attack token, otherwise the one closest to the target.

#pragma once

#include "CoreMinimal.h"

namespace EnemyBufferLink
{
	struct FCandidate
	{
		float DistanceToTarget = 0.f;
		bool bHasToken = false;
		/** In range and in sight of the buffer. */
		bool bReachable = false;
	};

	/** Index of the ally to link, INDEX_NONE when none can be reached. */
	TYPICALSHOOTER_API int32 Choose(TConstArrayView<FCandidate> Candidates);
}
