#include "UI/Slate/SlatePolygon.h"

#include "Framework/Application/SlateApplication.h"
#include "Hex/HexFaces.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "UI/Style/HudStyle.h"

void SlatePolygon::Fill(const TArray<FVector2D>& Points, const FLinearColor& LinearColor, const FGeometry& Geometry,
	FSlateWindowElementList& Elements, const int32 Layer)
{
	const FSlateBrush* Brush = FCoreStyle::Get().GetBrush(HudStyle::Get().PolygonBrush);
	const FSlateResourceHandle Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Brush);
	if (!Handle.IsValid())
	{
		return;
	}
	const FColor Color = LinearColor.ToFColor(true);
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Geometry.GetAccumulatedRenderTransform(),
			FVector2f(Points[Index]), FVector2f::UnitVector / 2.f, Color));
		if (Index > 1)
		{
			Indices.Append({0, static_cast<SlateIndex>(Index - 1), static_cast<SlateIndex>(Index)});
		}
	}
	FSlateDrawElement::MakeCustomVerts(Elements, Layer, Handle, Vertices, Indices, nullptr, 0, 0);
}

TArray<FVector2D> SlatePolygon::MakeHexFill(const FVector2D& Center, const float HexSize, const float Fraction)
{
	TArray<FVector2D> Points;
	if (Fraction <= 0.f)
	{
		return Points;
	}
	// The hex cut at the level: corners below it, plus the points where the outline crosses it.
	const double Level = Center.Y + HexSize * (1.0 - 2.0 * FMath::Min(Fraction, 1.f));
	auto Corner = [&Center, HexSize](const int32 Index)
	{
		const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * Index + 180.0 / 2.0);
		return Center + HexSize * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
	};
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		const FVector2D From = Corner(Index);
		const FVector2D To = Corner(Index + 1);
		const bool bFromFilled = From.Y >= Level - UE_KINDA_SMALL_NUMBER;
		const bool bToFilled = To.Y >= Level - UE_KINDA_SMALL_NUMBER;
		if (bFromFilled)
		{
			Points.Add(From);
		}
		if (bFromFilled != bToFilled)
		{
			Points.Add(FMath::Lerp(From, To, (Level - From.Y) / (To.Y - From.Y)));
		}
	}
	return Points;
}
