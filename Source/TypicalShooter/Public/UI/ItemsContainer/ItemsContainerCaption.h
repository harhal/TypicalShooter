// A caption over a container's grid (LevelStructures D2, D3): what the container is about, e.g. a shop offer's goods,
// price and how to trade.

#pragma once

#include "CoreMinimal.h"

struct FItemsContainerCaption
{
	/** The headline (a shop offer: its goods). */
	FText Title;
	/** A detail line (a shop offer: the price and how much of it lies inside). */
	FText Detail;
	/** What to do with the container. */
	FText Hint;

	bool IsEmpty() const { return Title.IsEmpty() && Detail.IsEmpty() && Hint.IsEmpty(); }
	bool operator==(const FItemsContainerCaption& Other) const
	{
		return Title.EqualTo(Other.Title) && Detail.EqualTo(Other.Detail) && Hint.EqualTo(Other.Hint);
	}
};
