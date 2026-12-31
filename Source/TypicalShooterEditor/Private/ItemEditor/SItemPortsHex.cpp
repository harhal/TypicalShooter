#include "SItemPortsHex.h"

#include "EditorLook/EditorHex.h"
#include "EditorLook/EditorLookSettings.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "ItemEditor/ItemPortLook.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"
#include "UI/Slate/SlatePolygon.h"

void SItemPortsHex::Construct(const FArguments& InArgs)
{
	Ports = InArgs._Ports;
	Icon = InArgs._Icon;
	OnFaceClicked = InArgs._OnFaceClicked;
}

FVector2D SItemPortsHex::ComputeDesiredSize(float) const
{
	const float HexSize = UItemEditorSettings::Get().HexSize;
	return FVector2D(UE_SQRT_3 * HexSize, 2.f * HexSize);
}

int32 SItemPortsHex::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& WidgetStyle, bool bParentEnabled) const
{
	const TArray<FItemPort> Shown = Ports.Get();
	int32 TopLayer = LayerId;
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		const EHexFace Face = HexFaces::FromIndex(Index);
		const FItemPort* Port = Shown.FindByPredicate([Face](const FItemPort& Each) { return Each.Face == Face; });
		TopLayer = FMath::Max(TopLayer, PaintFace(Face, Port, Geometry, OutDrawElements, LayerId));
	}
	return PaintMiddle(Geometry, OutDrawElements, TopLayer + 1);
}

int32 SItemPortsHex::PaintFace(const EHexFace Face, const FItemPort* Port, const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements,
	const int32 LayerId) const
{
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	const FVector2D Size = Geometry.GetLocalSize();
	const FVector2D Centre = Size * 0.5;
	const TPair<FVector2D, FVector2D> Ends = EditorHex::GetFaceCorners(Size, Look.HoveredLineWidth, Face);
	const TArray<FVector2D> Sector = { Centre, Ends.Key, Ends.Value };
	SlatePolygon::Fill(Sector, ItemPortLook::GetColor(Port), Geometry, OutDrawElements, LayerId);

	TArray<FVector2D> Outline = Sector;
	Outline.Add(Centre);
	const int32 LineLayer = LayerId + 1;
	FSlateDrawElement::MakeLines(OutDrawElements, LineLayer, Geometry.ToPaintGeometry(), Outline, ESlateDrawEffect::None,
		Hovered == Face ? FLinearColor::White : Look.LineColor, true, Hovered == Face ? Look.HoveredLineWidth : Look.LineWidth);

	const FText Name = ItemPortLook::GetName(Port);
	const FSlateFontInfo Font = FAppStyle::GetFontStyle(UEditorLookSettings::Get().SmallFont);
	const FVector2D NameSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Name, Font);
	const FVector2D At = FMath::Lerp(Centre, (Ends.Key + Ends.Value) * 0.5, Look.NameShare) - NameSize * 0.5;
	FSlateDrawElement::MakeText(OutDrawElements, LineLayer + 1, Geometry.ToPaintGeometry(NameSize, FSlateLayoutTransform(At)), Name, Font,
		ESlateDrawEffect::None, Look.NameColor);
	return LineLayer + 1;
}

int32 SItemPortsHex::PaintMiddle(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, const int32 LayerId) const
{
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	const FVector2D Size = Geometry.GetLocalSize();
	const FVector2D Inner = Size * Look.MiddleShare;
	TArray<FVector2D> Corners = EditorHex::GetCorners(Inner, 0.f);
	for (FVector2D& Corner : Corners)
	{
		Corner += (Size - Inner) * 0.5;
	}
	SlatePolygon::Fill(Corners, Look.MiddleColor, Geometry, OutDrawElements, LayerId);
	const int32 IconLayer = LayerId + 1;
	if (UTexture2D* Texture = Icon.Get())
	{
		const FVector2D IconSize(Look.IconSize, Look.IconSize);
		IconBrush.SetResourceObject(Texture);
		FSlateDrawElement::MakeBox(OutDrawElements, IconLayer, Geometry.ToPaintGeometry(IconSize, FSlateLayoutTransform((Size - IconSize) * 0.5)), &IconBrush);
	}
	return IconLayer;
}

FReply SItemPortsHex::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const TOptional<EHexFace> Face = EditorHex::FindFace(Geometry.GetLocalSize(), Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()),
		UItemEditorSettings::Get().MiddleShare);
	if (!Face)
	{
		return FReply::Unhandled();
	}
	OnFaceClicked.ExecuteIfBound(*Face);
	return FReply::Handled();
}

FReply SItemPortsHex::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Hovered = EditorHex::FindFace(Geometry.GetLocalSize(), Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()), UItemEditorSettings::Get().MiddleShare);
	Invalidate(EInvalidateWidgetReason::Paint);
	return FReply::Unhandled();
}

void SItemPortsHex::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	Hovered.Reset();
	Invalidate(EInvalidateWidgetReason::Paint);
}
