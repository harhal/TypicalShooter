#pragma once

#include "CoreMinimal.h"

/**
 * Outline of the selected interaction target (Docs/Features/Interaction.md, R8): its visible primitives render into
 * custom depth with StencilValue; the post-process material M_PP_InteractionOutline draws the outline from the stencil.
 * Collision shapes are left alone.
 */
namespace InteractionHighlight
{
	constexpr int32 StencilValue = 1;

	/** Turns the highlight of Actor on or off (nullptr: nothing). */
	TYPICALSHOOTER_API void Apply(AActor* Actor, bool bHighlighted);
}
