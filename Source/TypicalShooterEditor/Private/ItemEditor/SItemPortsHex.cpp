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
	Strength = InArgs._Strength;
	OnFaceClicked = InArgs._OnFaceClicked;
	OnClicked = InArgs._OnClicked;
	HexSize = InArgs._HexSize;
	IconSize = InArgs._IconSize;
	LineColor = InArgs._LineColor;
}

FVector2D SItemPortsHex::ComputeDesiredSize(float) const
{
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
	SlatePolygon::Fill(Sector, FMath::Lerp(ItemPortLook::GetColor(nullptr), ItemPortLook::GetColor(Port), Strength.Get()), Geometry, OutDrawElements, LayerId);

	TArray<FVector2D> Outline = Sector;
	Outline.Add(Centre);
	const int32 LineLayer = LayerId + 1;
	const bool bHovered = Hovered == Face || (OnClicked.IsBound() && IsHovered());
	FSlateDrawElement::MakeLines(OutDrawElements, LineLayer, Geometry.ToPaintGeometry(), Outline, ESlateDrawEffect::None,
		bHovered ? FLinearColor::White : LineColor, true, bHovered ? Look.HoveredLineWidth : Look.LineWidth);
	if (Port && OnFaceClicked.IsBound())
	{
		PaintName(*Port, FMath::Lerp(Centre, (Ends.Key + Ends.Value) * 0.5, Look.NameShare), Geometry, OutDrawElements, LineLayer + 1);
	}
	return LineLayer + 1;
}

void SItemPortsHex::PaintName(const FItemPort& Port, const FVector2D& Middle, const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements,
	const int32 LayerId) const
{

	const FText Name = ItemPortLook::GetName(&Port);
	const FSlateFontInfo Font = FAppStyle::GetFontStyle(UEditorLookSettings::Get().SmallFont);
	const FVector2D NameSize = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Name, Font);
	const FVector2D At = Middle - NameSize * 0.5;
	FSlateDrawElement::MakeText(OutDrawElements, LayerId, Geometry.ToPaintGeometry(NameSize, FSlateLayoutTransform(At)), Name, Font,
		ESlateDrawEffect::None, UItemEditorSettings::Get().NameColor);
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
		const FVector2D Side(IconSize, IconSize);
		IconBrush.SetResourceObject(Texture);
		FSlateDrawElement::MakeBox(OutDrawElements, IconLayer, Geometry.ToPaintGeometry(Side, FSlateLayoutTransform((Size - Side) * 0.5)), &IconBrush,
			ESlateDrawEffect::None, FLinearColor::White.CopyWithNewOpacity(Strength.Get()));
	}
	return IconLayer;
}

FReply SItemPortsHex::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (OnClicked.IsBound())
	{
		OnClicked.Execute(Event.GetEffectingButton());
		return FReply::Handled();
	}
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
	Hovered = OnClicked.IsBound() ? TOptional<EHexFace>() : EditorHex::FindFace(Geometry.GetLocalSize(), Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()), UItemEditorSettings::Get().MiddleShare);
	Invalidate(EInvalidateWidgetReason::Paint);
	return FReply::Unhandled();
}

void SItemPortsHex::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	Hovered.Reset();
	Invalidate(EInvalidateWidgetReason::Paint);
}
