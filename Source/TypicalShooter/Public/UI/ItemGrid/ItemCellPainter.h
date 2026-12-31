// Draws an item's cell (ItemUpgrades R38b) and the marks of empty cells (R38a) in the space of one widget. Every call returns the layer above
// what it drew.

#pragma once

#include "CoreMinimal.h"
#include "Hex/HexFaces.h"

class FItemCellArt;
class FSlateWindowElementList;
struct FGameplayTag;
struct FGeometry;
struct FItemPortDisplay;
struct FSlateBrush;

namespace ItemCellGeometry
{
	/** Unit vector from the centre of a cell to the middle of Face. */
	TYPICALSHOOTER_API FVector2D GetDirection(EHexFace Face);
	/** Centre of the icon of a port on Face. */
	TYPICALSHOOTER_API FVector2D GetPortCenter(const FVector2D& Cell, float HexSize, EHexFace Face);
	/** Corners of a pointy-top hex, clockwise from the upper right one. */
	TYPICALSHOOTER_API TArray<FVector2D> GetCorners(const FVector2D& Cell, float HexSize);
}

struct FItemCellPainter
{
	const FItemCellArt& Art;
	const FGeometry& Geometry;
	FSlateWindowElementList& Elements;
	float HexSize = 1.f;
	float Opacity = 1.f;

	/** The frame with the hexagon in the colour of the rarity; unset = no rarity. */
	int32 PaintFrame(const FVector2D& Center, const TOptional<FLinearColor>& Rarity, int32 Layer) const;
	int32 PaintPorts(const FVector2D& Center, TConstArrayView<FItemPortDisplay> Ports, int32 Layer) const;
	/** Extension: 0 = folded, 1 = out in the neighbour's cell; it points to the item at Center. */
	int32 PaintArrow(const FVector2D& Center, EHexFace Face, const FGameplayTag& Takes, float Extension, int32 Layer) const;
	/** Upright, Size x Size. */
	int32 PaintIcon(const FVector2D& Center, const FSlateBrush& Icon, float Size, const FLinearColor& Color, int32 Layer) const;
	/** Icons of what an empty cell takes, in a row. */
	int32 PaintTakes(const FVector2D& Center, TConstArrayView<FGameplayTag> Takes, int32 Layer) const;
	/** Dash = share of an edge drawn from each corner; 1 closes the outline. */
	int32 PaintOutline(const FVector2D& Center, float Size, float Dash, const FLinearColor& Color, int32 Layer) const;
	/** Over what lies in a cell that does not work, and around a cell a fuse protects. */
	int32 PaintDisabled(const FVector2D& Center, int32 Layer) const;
	int32 PaintProtected(const FVector2D& Center, int32 Layer) const;
};
