#include "SLevelCoreCell.h"

#include "Framework/Application/SlateApplication.h"
#include "LevelTileEditor/LevelCoreCellColors.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"

namespace SLevelCoreCellPrivate
{
	/** Corners of a pointy-top hexagon filling Size (as SHhGridPanel arranges its cells), shrunk by Inset. */
	TArray<FVector2D> GetCorners(const FVector2D& Size, const float Inset)
	{
		const FVector2D Centre = Size * 0.5;
		const double Radius = Size.Y * 0.5 - Inset;
		TArray<FVector2D> Corners;
		for (int32 Corner = 0; Corner < 6; ++Corner)
		{
			const double Angle = FMath::DegreesToRadians(-90.0 + 60.0 * Corner);
			Corners.Add(Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		return Corners;
	}

	void PaintFill(const FGeometry& Geometry, FSlateWindowElementList& Out, const int32 Layer, const TArray<FVector2D>& Corners, const FLinearColor& Color)
	{
		const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FAppStyle::GetBrush("WhiteBrush"));
		const FSlateRenderTransform Transform = Geometry.GetAccumulatedRenderTransform();
		TArray<FSlateVertex> Verts;
		const FVector2D Centre = Geometry.GetLocalSize() * 0.5;
		Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, FVector2f(Centre), FVector2f(0.5f, 0.5f), Color.ToFColor(true)));
		for (const FVector2D& Corner : Corners)
		{
			Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Transform, FVector2f(Corner), FVector2f(0.5f, 0.5f), Color.ToFColor(true)));
		}
		TArray<SlateIndex> Indices;
		for (int32 Corner = 0; Corner < 6; ++Corner)
		{
			Indices.Append({0, static_cast<SlateIndex>(1 + Corner), static_cast<SlateIndex>(1 + (Corner + 1) % 6)});
		}
		FSlateDrawElement::MakeCustomVerts(Out, Layer, Handle, Verts, Indices, nullptr, 0, 0);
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

int32 SLevelCoreCell::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const
{
	using namespace SLevelCoreCellPrivate;
	const TArray<FVector2D> Corners = GetCorners(Geometry.GetLocalSize(), 1.5f);
	const TOptional<ELevelTileCellRole> Current = Role.Get();
	if (Current.IsSet())
	{
		PaintFill(Geometry, OutDrawElements, LayerId, Corners, LevelCoreCellColors::Get(*Current));
	}
	TArray<FVector2D> Outline = Corners;
	Outline.Add(Corners[0]);
	const FLinearColor Line = IsHovered() ? FLinearColor::White : FLinearColor(0.2f, 0.2f, 0.2f);
	FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 1, Geometry.ToPaintGeometry(), Outline, ESlateDrawEffect::None, Line, true, IsHovered() ? 2.f : 1.f);
	if (Offset == FHhAxialCoord(0, 0))
	{
		// The anchor: the prefab's origin.
		const FVector2D Dot(8.0, 8.0);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, Geometry.ToPaintGeometry(Dot, FSlateLayoutTransform((Geometry.GetLocalSize() - Dot) * 0.5)),
			FAppStyle::GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor::Black);
	}
	if (const int32 Slots = SlotCount.Get(); Slots > 0)
	{
		// Slots: a gold Mark with their count over the cell's top.
		const FVector2D Mark(16.0, 14.0);
		const FVector2D At((Geometry.GetLocalSize().X - Mark.X) * 0.5, Geometry.GetLocalSize().Y * 0.18);
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2, Geometry.ToPaintGeometry(Mark, FSlateLayoutTransform(At)),
			FAppStyle::GetBrush("WhiteBrush"), ESlateDrawEffect::None, FLinearColor(1.f, 0.8f, 0.1f));
		FSlateDrawElement::MakeText(OutDrawElements, LayerId + 3, Geometry.ToPaintGeometry(Mark, FSlateLayoutTransform(At + FVector2D(4.0, -1.0))),
			FText::AsNumber(Slots), FAppStyle::GetFontStyle("SmallFont"), ESlateDrawEffect::None, FLinearColor::Black);
	}
	for (const int32 Facing : PartFacings.Get())
	{
		// A part: an arrow from the centre to the face its +X points at (screen +X right, +Y down, as the grid).
		const double Angle = FMath::DegreesToRadians(60.0 * Facing);
		const FVector2D Centre = Geometry.GetLocalSize() * 0.5;
		const FVector2D Dir(FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector2D Side(-Dir.Y, Dir.X);
		const double Length = Geometry.GetLocalSize().Y * 0.36;
		const FVector2D Tip = Centre + Dir * Length;
		const TArray<FVector2D> Arrow = {Centre, Tip, Tip - Dir * 6.0 + Side * 4.0, Tip, Tip - Dir * 6.0 - Side * 4.0};
		FSlateDrawElement::MakeLines(OutDrawElements, LayerId + 3, Geometry.ToPaintGeometry(), Arrow, ESlateDrawEffect::None,
			FLinearColor(0.f, 0.9f, 1.f), true, 2.5f);
	}
	return LayerId + 3;
}

FReply SLevelCoreCell::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	OnClicked.ExecuteIfBound(Offset, Event.GetEffectingButton());
	return FReply::Handled();
}
