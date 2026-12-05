#pragma once

#include "CoreMinimal.h"

/**
 * Which interaction candidate is selected (Docs/Features/Interaction.md, R3). Follows the first candidate until the
 * player steps manually; then stays pinned to that candidate while it is in the list. Steps clamp at the ends.
 * KeyT identifies a candidate (TWeakObjectPtr<AActor> in game code, ints in tests).
 */
template <typename KeyT>
class TInteractionSelection
{
public:
	/** Replaces the (already sorted) candidates, keeping a pinned selection when it is still present. */
	void SetCandidates(const TArray<KeyT>& SortedCandidates)
	{
		Candidates = SortedCandidates;
		const int32 PinnedIndex = Pinned.IsSet() ? Candidates.IndexOfByKey(Pinned.GetValue()) : INDEX_NONE;
		if (PinnedIndex == INDEX_NONE)
		{
			Pinned.Reset();
		}
		SelectedIndex = PinnedIndex != INDEX_NONE ? PinnedIndex : FirstIndex();
	}

	/** Moves the selection by Delta rows (negative = up), clamped to the list, and pins it. */
	void Step(const int32 Delta)
	{
		if (Candidates.IsEmpty())
		{
			return;
		}
		SelectedIndex = FMath::Clamp(SelectedIndex + Delta, 0, Candidates.Num() - 1);
		Pinned = Candidates[SelectedIndex];
	}

	/** Index into the candidates, INDEX_NONE when the list is empty. */
	int32 GetSelectedIndex() const { return SelectedIndex; }

	const KeyT* GetSelected() const
	{
		return Candidates.IsValidIndex(SelectedIndex) ? &Candidates[SelectedIndex] : nullptr;
	}

	const TArray<KeyT>& GetCandidates() const { return Candidates; }
	bool IsPinned() const { return Pinned.IsSet(); }

private:
	int32 FirstIndex() const { return Candidates.IsEmpty() ? INDEX_NONE : 0; }

	TArray<KeyT> Candidates;
	TOptional<KeyT> Pinned;
	int32 SelectedIndex = INDEX_NONE;
};
