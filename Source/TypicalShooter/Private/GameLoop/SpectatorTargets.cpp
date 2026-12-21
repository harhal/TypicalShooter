#include "GameLoop/SpectatorTargets.h"

AActor* SpectatorTargets::Next(const TArray<AActor*>& Candidates, const AActor* Current, const int32 Step)
{
	if (Candidates.IsEmpty())
	{
		return nullptr;
	}
	const int32 Index = Candidates.IndexOfByKey(Current);
	if (Index == INDEX_NONE)
	{
		return Candidates[0];
	}
	const int32 Count = Candidates.Num();
	return Candidates[((Index + Step) % Count + Count) % Count];
}
