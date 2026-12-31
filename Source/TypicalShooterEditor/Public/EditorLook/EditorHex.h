// A pointy-top hexagon in the project's own editor windows: its corners and the face under the mouse.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"

namespace EditorHex
{
	/** From the top one clockwise. Fills the height of Size, shrunk by Inset. */
	TYPICALSHOOTEREDITOR_API TArray<FVector2D> GetCorners(const FVector2D& Size, float Inset);
	/** The two corners Face lies between. */
	TYPICALSHOOTEREDITOR_API TPair<FVector2D, FVector2D> GetFaceCorners(const FVector2D& Size, float Inset, EHexFace Face);
	/** From the centre to Face, unit. */
	TYPICALSHOOTEREDITOR_API FVector2D GetDirection(EHexFace Face);
	/** Unset outside the hexagon and closer to the centre than MiddleShare of the way to the face. */
	TYPICALSHOOTEREDITOR_API TOptional<EHexFace> FindFace(const FVector2D& Size, const FVector2D& Position, float MiddleShare);
}
