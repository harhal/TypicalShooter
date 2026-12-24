#include "SLevelCoreCell.h"

#include "EditorLook/EditorLookSettings.h"
#include "Hex/HexFaces.h"
#include "LevelTileEditor/LevelCoreCellColors.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudStyle.h"

namespace SLevelCoreCellPrivate
{
	/** Corners of a pointy-top hexagon filling Size (as SHhGridPanel arranges its cells), shrunk by Inset. */
	TArray<FVector2D> GetCorners(const FVector2D& Size, const float Inset)
	{
		const FVector2D Centre = Size * 0.5;
		const double Radius = Size.Y * 0.5 - Inset;
		TArray<FVector2D> Corners;
		for (int32 Corner = 0; Corner < HexFaces::Num; ++Corner)
		{
			const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * Corner - 180.0 / 2.0);
			Corners.Add(Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		return Corners;
	}
}

void SLevelCoreCell::Construct(const FArguments& InArgs)
{
	Offset = InArgs._Offset;
	Role = InArgs._Role;
	SlotCount = InArgs._SlotCount;
	PartFacings = InArgs._PartFacings;
	OnClicked = InArgs._OnClicked;
}

FVector2D SLevelCoreCell::ComputeDesiredSize(float) const
{
	const float HexSize = ULevelTileEditorSettings::Get().HexSize;
	return FVector2D(UE_SQRT_3 * HexSize, 2.f * HexSize);
}

int32 SLevelCoreCell::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const
{
	const ULevelTileEditorSettings& Look = ULevelTileEditorSettings::Get();
	const TArray<FVector2D> Corners = SLevelCoreCellPrivate::GetCorners(Geometry.GetLocalSize(), Look.CellInset);
	const TOptional<ELevelTileCellRole> Current = Role.Get();
	if (Current.IsSet())
	{
		SlatePolygon::Fill(Corners, LevelCoreCellColors::Get(*Current), Geometry, OutDrawElements, LayerId);
	}
	TArray<FVector2D> Outline = Corners;
	Outline.Add(Corners[0]);
	FSlateDrawElement::MakeLines(OutDrawElements, ++LayerId, Geometry.ToPaintGeometry(), Outline, ESlateDrawEffect::None,
		IsHovered() ? FLinearColor::White : Look.CellLineColor, true, IsHovered() ? Look.HoveredCellLineWidth : 1.f);
	return PaintMarks(Geometry, OutDrawElements, ++LayerId);
}

int32 SLevelCoreCell::PaintMarks(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const ULevelTileEditorSettings& Look = ULevelTileEditorSettings::Get();
	const FVector2D Size = Geometry.GetLocalSize();
	if (Offset == FHhAxialCoord(0, 0))
	{
		// The anchor: the prefab's origin.
		const FVector2D Dot(Look.AnchorSize, Look.AnchorSize);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Geometry.ToPaintGeometry(Dot, FSlateLayoutTransform((Size - Dot) * 0.5)),
			HudStyle::WhiteBrush(), ESlateDrawEffect::None, FLinearColor::Black);
	}
	const int32 Slots = SlotCount.Get();
	const FVector2D& Mark = Look.SlotMarkSize;
	const FVector2D At((Size.X - Mark.X) * 0.5, Size.Y * Look.SlotMarkTop);
	if (Slots > 0)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Geometry.ToPaintGeometry(Mark, FSlateLayoutTransform(At)),
			HudStyle::WhiteBrush(), ESlateDrawEffect::None, Look.SlotMarkColor);
	}
	++LayerId;
	if (Slots > 0)
	{
		FSlateDrawElement::MakeText(OutDrawElements, LayerId, Geometry.ToPaintGeometry(Mark, FSlateLayoutTransform(At + Look.SlotCountOffset)),
			FText::AsNumber(Slots), FAppStyle::GetFontStyle(UEditorLookSettings::Get().SmallFont), ESlateDrawEffect::None, FLinearColor::Black);
	}
	for (const int32 Facing : PartFacings.Get())
	{
		// A part: an arrow from the centre to the face its +X points at (screen +X right, +Y down, as the grid).
		const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * Facing);
		const FVector2D Centre = Size * 0.5;
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Side = FVector2D(-Dir.Y, Dir.X) * Look.ArrowHead.Y;
		const FVector2D Tip = Centre + Dir * Size.Y * Look.ArrowLength;
		const FVector2D Back = Tip - Dir * Look.ArrowHead.X;
		const TArray<FVector2D> Arrow = {Centre, Tip, Back + Side, Tip, Back - Side};
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None,
			Look.ArrowColor, true, Look.ArrowWidth);
	}
	return LayerId;
}

FReply SLevelCoreCell::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	OnClicked.ExecuteIfBound(Offset, Event.GetEffectingButton());
	return FReply::Handled();
}
