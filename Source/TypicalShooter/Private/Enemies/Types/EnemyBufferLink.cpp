#include "Enemies/Types/EnemyBufferLink.h"

int32 EnemyBufferLink::Choose(const TConstArrayView<FCandidate> Candidates)
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Candidates.Num(); ++Index)
	{
		const FCandidate& C = Candidates[Index];
		if (!C.bReachable)
		{
			continue;
		}
		if (Best == INDEX_NONE)
		{
			Best = Index;
			continue;
		}
		const FCandidate& B = Candidates[Best];
		const bool bBetter = C.bHasToken != B.bHasToken ? C.bHasToken : C.DistanceToTarget < B.DistanceToTarget;
		Best = bBetter ? Index : Best;
	}
	return Best;
}
