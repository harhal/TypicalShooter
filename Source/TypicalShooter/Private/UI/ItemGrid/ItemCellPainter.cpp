#include "UI/ItemGrid/ItemCellPainter.h"

#include "Rendering/DrawElements.h"
#include "UI/InventoryCellMetrics.h"
#include "UI/ItemGrid/ItemCellArt.h"
#include "UI/ItemGrid/ItemCellSettings.h"
#include "UI/ItemGrid/ItemGridDisplay.h"
#include "UI/Slate/SlatePolygon.h"
#include "UI/Style/HudStyle.h"

FVector2D ItemCellGeometry::GetDirection(const EHexFace Face)
{
	const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * static_cast<int32>(Face));
	return FVector2D(FMath::Cos(Angle), FMath::Sin(Angle));
}

FVector2D ItemCellGeometry::GetPortCenter(const FVector2D& Cell, const float HexSize, const EHexFace Face)
{
	return Cell + HexSize * UItemCellSettings::Get().PortIconDistance * GetDirection(Face);
}

TArray<FVector2D> ItemCellGeometry::GetCorners(const FVector2D& Cell, const float HexSize)
{
	TArray<FVector2D> Corners;
	for (int32 Corner = 0; Corner < HexFaces::Num; ++Corner)
	{
		const double Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * Corner - HexFaces::StepDegrees * 0.5);
		Corners.Add(Cell + HexSize * FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)));
	}
	return Corners;
}

int32 FItemCellPainter::PaintFrame(const FVector2D& Center, const TOptional<FLinearColor>& Rarity, const int32 Layer) const
{
	const FVector2D Size = 2.0 * HexSize * FVector2D(UE_SQRT_3 * 0.5, 1.0);
	const auto Place = Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Center - Size * 0.5));
	FSlateDrawElement::MakeBox(Elements, Layer, Place, &Art.Frame, ESlateDrawEffect::None, FLinearColor::White.CopyWithNewOpacity(Opacity));
	const FLinearColor Color = Rarity.Get(HudStyle::Color(EHudColor::TextDim));
	FSlateDrawElement::MakeBox(Elements, Layer + 1, Place, &Art.Plate, ESlateDrawEffect::None, Color.CopyWithNewOpacity(Opacity));
	return Layer + 1 + 1;
}

int32 FItemCellPainter::PaintPorts(const FVector2D& Center, const TConstArrayView<FItemPortDisplay> Ports, const int32 Layer) const
{
	for (const FItemPortDisplay& Port : Ports)
	{
		if (const FItemCellArt::FTagArt* Look = Art.Find(Port.Takes))
		{
			PaintIcon(ItemCellGeometry::GetPortCenter(Center, HexSize, Port.Face), Look->Icon, HexSize * UItemCellSettings::Get().PortIconSize, Look->Color, Layer);
		}
	}
	return Layer + 1;
}

int32 FItemCellPainter::PaintArrow(const FVector2D& Center, const EHexFace Face, const FGameplayTag& Takes, const float Extension, const int32 Layer) const
{
	const UItemCellSettings& Settings = UItemCellSettings::Get();
	const FItemCellArt::FTagArt* Look = Art.Find(Takes);
	const float Seen = FMath::Lerp(Settings.ArrowFolded, 1.f, Extension);
	// The far end comes out first: only that part of the picture is drawn.
	FSlateBrush Part = Art.Arrow;
	Part.SetUVRegion(FBox2f(FVector2f(1.f - Seen, 0.f), FVector2f(1.f, 1.f)));
	const FVector2D Size = HexSize * FVector2D(Settings.ArrowSize.X * Seen, Settings.ArrowSize.Y);
	const FVector2D Middle = Center + ItemCellGeometry::GetDirection(Face) * (HexSize * Settings.ArrowDistance + Size.X * 0.5);
	const float Angle = FMath::DegreesToRadians(HexFaces::StepDegrees * static_cast<int32>(Face));
	FSlateDrawElement::MakeRotatedBox(Elements, Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Middle - Size * 0.5)), &Part,
		ESlateDrawEffect::None, Angle, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement,
		(Look ? Look->Color : FLinearColor::White).CopyWithNewOpacity(Opacity));
	return Layer + 1;
}

int32 FItemCellPainter::PaintIcon(const FVector2D& Center, const FSlateBrush& Icon, const float Size, const FLinearColor& Color, const int32 Layer) const
{
	const FVector2D Box(Size, Size);
	FSlateDrawElement::MakeBox(Elements, Layer, Geometry.ToPaintGeometry(Box, FSlateLayoutTransform(Center - Box * 0.5)), &Icon,
		ESlateDrawEffect::None, Color.CopyWithNewOpacity(Color.A * Opacity));
	return Layer + 1;
}

int32 FItemCellPainter::PaintTakes(const FVector2D& Center, const TConstArrayView<FGameplayTag> Takes, const int32 Layer) const
{
	const float Size = HexSize * UItemCellSettings::Get().PlaceIconSize / FMath::Max(1, Takes.Num());
	for (int32 Index = 0; Index < Takes.Num(); ++Index)
	{
		if (const FItemCellArt::FTagArt* Look = Art.Find(Takes[Index]))
		{
			const double Offset = Index - (Takes.Num() - 1) * 0.5;
			PaintIcon(Center + FVector2D(Offset * Size, 0.0), Look->Icon, Size, Look->Color, Layer);
		}
	}
	return Layer + 1;
}

int32 FItemCellPainter::PaintOutline(const FVector2D& Center, const float Size, const float Dash, const FLinearColor& Color, const int32 Layer) const
{
	const float Thickness = FInventoryCellMetrics(HexSize).GetLineThickness();
	const FLinearColor Tint = Color.CopyWithNewOpacity(Color.A * Opacity);
	const TArray<FVector2D> Corners = ItemCellGeometry::GetCorners(Center, Size);
	for (int32 Corner = 0; Corner < Corners.Num(); ++Corner)
	{
		// The dashes at both sides of a corner are one line: a bracket.
		const FVector2D& Previous = Corners[HexFaces::Wrap(Corner - 1)];
		const FVector2D& Next = Corners[HexFaces::Wrap(Corner + 1)];
		const TArray<FVector2D> Bracket = { FMath::Lerp(Corners[Corner], Previous, Dash), Corners[Corner], FMath::Lerp(Corners[Corner], Next, Dash) };
		FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(), Bracket, ESlateDrawEffect::None, Tint, false, Thickness);
	}
	return Layer + 1;
}

int32 FItemCellPainter::PaintDisabled(const FVector2D& Center, const int32 Layer) const
{
	const UItemCellSettings& Look = UItemCellSettings::Get();
	const FLinearColor Color = Look.DisabledColor.CopyWithNewOpacity(Look.DisabledColor.A * Opacity);
	SlatePolygon::Fill(SlatePolygon::MakeHexFill(Center, HexSize * Look.DisabledFill, 1.f), Color, Geometry, Elements, Layer);
	return PaintOutline(Center, HexSize * Look.DisabledFill, 1.f, Look.DisabledColor.CopyWithNewOpacity(1.f), Layer + 1);
}

int32 FItemCellPainter::PaintProtected(const FVector2D& Center, const int32 Layer) const
{
	const UItemCellSettings& Look = UItemCellSettings::Get();
	return PaintOutline(Center, HexSize * Look.ProtectedOutline, 1.f, Look.ProtectedColor, Layer);
}
