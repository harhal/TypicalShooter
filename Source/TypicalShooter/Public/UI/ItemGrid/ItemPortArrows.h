// The arrows of the ports (ItemUpgrades R38c): each lies folded at its port, slides out into the cell of the upgrade when one gets connected
// and back when it is gone. Only the movement, no widgets.

#pragma once

#include "CoreMinimal.h"
#include "UI/ItemGrid/ItemGridDisplay.h"

struct FItemPortArrow
{
	TWeakObjectPtr<UInventoryItem> Base;
	FHhAxialCoord Location;
	EHexFace Face = EHexFace::Right;
	FGameplayTag Takes;
	/** Where it goes to. */
	bool bOut = false;
	/** The base works nowhere. */
	bool bIdle = false;
	/** 0 = folded, 1 = out. */
	float Extension = 0.f;
};

class TYPICALSHOOTER_API FItemPortArrows
{
public:
	/** Arrows of the ports that were there keep their extension, all others start folded. The first display is shown as it is. */
	void SetDisplay(const FItemGridDisplay& Display);
	/** Time = seconds of the whole way. False when every arrow has arrived. */
	bool Advance(float DeltaTime, float Time);

	bool IsMoving() const;
	const TArray<FItemPortArrow>& Get() const { return Arrows; }

private:
	TArray<FItemPortArrow> Arrows;
	bool bShown = false;
};
