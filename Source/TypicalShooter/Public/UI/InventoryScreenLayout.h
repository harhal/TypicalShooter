// Geometry of the inventory screen (InventoryUI R-S1): the player's hex grid in the middle at full height, four panels
// in the corners of the screen that reach into the empty corners of the grid's bounding box along its slanted sides.
// Pure math in the screen's local units, y down.

#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"

enum class EInventoryPanel : uint8
{
	/** Top left: the displayed item. The whole left side without a container. */
	Item,
	/** Top right: picture of the character. */
	Character,
	/** Bottom left: the opened container. */
	Container,
	/** Bottom right: the character's stats. */
	Stats,
	Count,
};

struct TYPICALSHOOTER_API FInventoryScreenLayout
{
	/** For a grid of GridRadius rings on a screen of Size. */
	static FInventoryScreenLayout Make(const FVector2D& Size, int32 GridRadius, bool bContainer);

	FVector2D ScreenSize = FVector2D::ZeroVector;
	float HexSize = 1.f;
	/** Bounding box of the player's grid. */
	FSlateRect Grid;
	/** Line of key hints under everything. */
	FSlateRect Hints;
	/** Between the grid and the container, in the corner its panel leaves free. */
	FSlateRect TakeAll;

	/** Background outline of a panel, clockwise; point 0 is at the edge of the screen and sees every other point (a
	 *  triangle fan from it fills the panel, which is not convex). */
	const TArray<FVector2D>& GetPanel(EInventoryPanel Panel) const { return Panels[static_cast<int32>(Panel)]; }
	/** Where a panel's widgets go: inside the outline. */
	const FSlateRect& GetContent(EInventoryPanel Panel) const { return Contents[static_cast<int32>(Panel)]; }

	/** Distance from the grid's centre to its slanted sides' line, along the normal at 30 degrees; also half its height. */
	static float GetApothem(int32 GridRadius, float HexSize) { return (GridRadius + 0.5f * GridRadius + 1.f) * HexSize; }

private:
	/** x of the left slanted side at height Y, the grid's gap included. */
	float GetLeftSide(float Y) const;
	TArray<FVector2D> MakeLeftPanel(float Top, float Bottom) const;
	/** Both left panels in one. */
	TArray<FVector2D> MakeWholeLeftPanel(float Top, float Bottom) const;
	/** Where a left panel ends at height Y. */
	FVector2D GetPanelSide(float Y) const;
	/** From the centre to the height where the slanted side comes out from behind the panels' vertical edge. */
	float GetBendOffset() const;

	FVector2D Center = FVector2D::ZeroVector;
	float SideDistance = 0.f;
	/** The panels' inner vertical edge beside the grid's side corners. */
	float PanelRight = 0.f;

	TStaticArray<TArray<FVector2D>, static_cast<int32>(EInventoryPanel::Count)> Panels;
	TStaticArray<FSlateRect, static_cast<int32>(EInventoryPanel::Count)> Contents;
};
