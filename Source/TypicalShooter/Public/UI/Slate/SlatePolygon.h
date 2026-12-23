// Filled polygons for Slate painting: the panels of the inventory screen, the filling of a cell.

#pragma once

#include "CoreMinimal.h"

struct FGeometry;
class FSlateWindowElementList;

namespace SlatePolygon
{
	/** Draws the triangle fan from the first point: every other point has to be visible from it. Points are in Geometry's
	 *  local units. */
	TYPICALSHOOTER_API void Fill(const TArray<FVector2D>& Points, const FLinearColor& LinearColor, const FGeometry& Geometry,
		FSlateWindowElementList& Elements, int32 Layer);

	/** The part of a pointy-top hex filled from its bottom corner up to Fraction (0..1) of its height; empty at 0. */
	TYPICALSHOOTER_API TArray<FVector2D> MakeHexFill(const FVector2D& Center, float HexSize, float Fraction);
}
