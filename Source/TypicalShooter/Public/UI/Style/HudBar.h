// Flat pixel progress bar of the HUD style: panel-coloured track, fill tinted per frame, frame-coloured border.
// Used by the health counter and the grenade / shield bars of the ammo counter.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"

class SWidget;

/** Brushes of a bar; owned by the widget that builds it (Slate keeps pointers to them). */
struct FHudBarStyle
{
	FProgressBarStyle Bar;
	FSlateBrush Frame;

	/** Fills the brushes from the HUD style palette. */
	void Init();
};

namespace HudBar
{
	/** Bar of Size (inside a FrameWidth border) filled left to right by Percent, in Color. */
	TYPICALSHOOTER_API TSharedRef<SWidget> Make(const FHudBarStyle& Style, FVector2D Size, float FrameWidth,
		TAttribute<TOptional<float>> Percent, TAttribute<FSlateColor> Color);
}
