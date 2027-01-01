// Does the player see an enemy, or is there a wall between (push and stun R19a)? Asks the world now and then, remembers the answer
// meanwhile.

#pragma once

#include "CoreMinimal.h"

class AActor;

struct TYPICALSHOOTER_API FEnemySight
{
	/** From Eye to the top or the middle of Enemy; Viewer and other pawns do not hide it. */
	bool Sees(const FVector& Eye, const AActor* Viewer, const AActor& Enemy, double Now, float Interval);

private:
	struct FAnswer
	{
		bool bSeen = false;
		double Time = 0.0;
	};
	TMap<TWeakObjectPtr<const AActor>, FAnswer> Answers;
};
