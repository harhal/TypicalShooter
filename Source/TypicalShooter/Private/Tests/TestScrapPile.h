// A pile of scrap with the looks a test gives it: the tests do not depend on the hand-edited piles.

#pragma once

#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileShape.h"
#include "TestScrapPile.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestScrapPile : public AScrapPile
{
	GENERATED_BODY()

public:
	/** Every new pile gets it. */
	static inline TWeakObjectPtr<UScrapPileShape> TestShape;

	ATestScrapPile()
	{
		GetPieces()->Shape = TestShape.Get();
		GetPieces()->SlideTime = 0.4f;
		GetPieces()->SlideSpread = 0.2f;
		GetPieces()->HopHeight = 10.f;
	}
};
