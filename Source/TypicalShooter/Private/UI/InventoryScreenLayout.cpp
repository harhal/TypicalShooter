#include "UI/InventoryScreenLayout.h"

#include "UI/InventoryGridFit.h"

namespace InventoryScreenLayout
{
	constexpr float Cos30 = 0.8660254f;
	constexpr float Sin30 = 0.5f;
	const FVector2D TakeAllSize(170.f, 40.f);
	const FVector2D DestroySize(140.f, 92.f);

	/** Other direction around the same first point. */
	void Flip(TArray<FVector2D>& Points)
	{
		Algo::Reverse(MakeArrayView(Points).RightChop(1));
	}

	TArray<FVector2D> MirrorX(TArray<FVector2D> Points, const float Width)
	{
		for (FVector2D& Point : Points)
		{
			Point.X = Width - Point.X;
		}
		Flip(Points);
		return Points;
	}

	FSlateRect MirrorX(const FSlateRect& Rect, const float Width)
	{
		return FSlateRect(Width - Rect.Right, Rect.Top, Width - Rect.Left, Rect.Bottom);
	}
}

float FInventoryScreenLayout::GetLeftSide(const float Y) const
{
	// Points at SideDistance from the centre along the normal (-cos 30, +-sin 30).
	return Center.X - (SideDistance - FMath::Abs(Y - Center.Y) * InventoryScreenLayout::Sin30) / InventoryScreenLayout::Cos30;
}

TArray<FVector2D> FInventoryScreenLayout::MakeLeftPanel(const float Top, const float Bottom) const
{
	const bool bUpper = Bottom <= Center.Y;
	const float Outer = bUpper ? Top : Bottom;
	const float Inner = bUpper ? Bottom : Top;
	// Height where the slanted side comes out from behind the panel's vertical edge.
	const float Offset = FMath::Max(0.f, (SideDistance - (Center.X - PanelRight) * InventoryScreenLayout::Cos30) / InventoryScreenLayout::Sin30);
	const float Bend = bUpper ? FMath::Clamp(Center.Y - Offset, Top, Bottom) : FMath::Clamp(Center.Y + Offset, Top, Bottom);

	TArray<FVector2D> Points = {FVector2D(Margin, Outer), FVector2D(FMath::Max(PanelRight, GetLeftSide(Outer)), Outer),
		FVector2D(FMath::Max(PanelRight, GetLeftSide(Bend)), Bend), FVector2D(PanelRight, Inner), FVector2D(Margin, Inner)};
	if (!bUpper)
	{
		InventoryScreenLayout::Flip(Points); // clockwise for both
	}
	return Points;
}

FInventoryScreenLayout FInventoryScreenLayout::Make(const FVector2D& Size, const int32 GridRadius)
{
	using namespace InventoryScreenLayout;
	FInventoryScreenLayout Out;
	Out.ScreenSize = Size;
	const float Bottom = Size.Y - Margin - HintsHeight;
	const FVector2D Available(Size.X - 2.f * (Margin + MinPanelWidth + Gap), Bottom - Margin);
	Out.HexSize = InventoryGridFit::GetHexSize(GridRadius, Available.ComponentMax(FVector2D::UnitVector));
	const FVector2D GridSize = InventoryGridFit::GetGridSize(GridRadius, Out.HexSize);
	Out.Center = FVector2D(0.5f * Size.X, 0.5f * (Margin + Bottom));
	Out.SideDistance = GetApothem(GridRadius, Out.HexSize) + Gap;
	Out.PanelRight = Out.Center.X - 0.5f * GridSize.X - Gap;
	Out.Grid = FSlateRect::FromPointAndExtent(Out.Center - 0.5f * GridSize, GridSize);
	Out.Hints = FSlateRect(Margin, Bottom, Size.X - Margin, Size.Y - Margin * 0.5f);

	const float HalfGap = 0.5f * Gap;
	const TArray<FVector2D> Upper = Out.MakeLeftPanel(Margin, Out.Center.Y - HalfGap);
	const TArray<FVector2D> Lower = Out.MakeLeftPanel(Out.Center.Y + HalfGap, Bottom - HalfGap);
	const FSlateRect UpperContent(Margin + Padding, Margin + Padding, Out.PanelRight - Padding, Out.Center.Y - HalfGap - Padding);
	const FSlateRect LowerContent(Margin + Padding, Out.Center.Y + HalfGap + Padding, Out.PanelRight - Padding, Bottom - HalfGap - Padding);
	auto Set = [&Out](const EInventoryPanel Panel, const TArray<FVector2D>& Outline, const FSlateRect& Content)
	{
		Out.Panels[static_cast<int32>(Panel)] = Outline;
		Out.Contents[static_cast<int32>(Panel)] = Content;
	};
	Set(EInventoryPanel::Item, Upper, UpperContent);
	Set(EInventoryPanel::Container, Lower, LowerContent);
	Set(EInventoryPanel::Character, MirrorX(Upper, Size.X), MirrorX(UpperContent, Size.X));
	Set(EInventoryPanel::Stats, MirrorX(Lower, Size.X), MirrorX(LowerContent, Size.X));

	// Against the slanted side, where the panel is wider than its content.
	auto InCorner = [&Out, &LowerContent](const FVector2D& BoxSize)
	{
		const float Top = LowerContent.Bottom - BoxSize.Y;
		const float Right = FMath::Max(Out.GetLeftSide(Top) - Padding, LowerContent.Right + Padding + BoxSize.X);
		return FSlateRect(Right - BoxSize.X, Top, Right, LowerContent.Bottom);
	};
	Out.TakeAll = InCorner(TakeAllSize);
	Out.Destroy = MirrorX(InCorner(DestroySize), Size.X);
	return Out;
}
