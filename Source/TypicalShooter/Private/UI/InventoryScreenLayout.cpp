#include "UI/InventoryScreenLayout.h"

#include "UI/InventoryGridFit.h"
#include "UI/InventoryUISettings.h"

namespace InventoryScreenLayout
{
	constexpr float Cos30 = UE_SQRT_3 / 2.f;
	constexpr float Sin30 = 1.f / 2.f;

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

FVector2D FInventoryScreenLayout::GetPanelSide(const float Y) const
{
	return FVector2D(FMath::Max(PanelRight, GetLeftSide(Y)), Y);
}

float FInventoryScreenLayout::GetBendOffset() const
{
	return FMath::Max(0.f, (SideDistance - (Center.X - PanelRight) * InventoryScreenLayout::Cos30) / InventoryScreenLayout::Sin30);
}

TArray<FVector2D> FInventoryScreenLayout::MakeWholeLeftPanel(const float Top, const float Bottom) const
{
	const float Margin = UInventoryUISettings::Get().ScreenMargin;
	const float Offset = GetBendOffset();
	// Only the middle of the screen's side sees around the grid's corner.
	return { FVector2D(Margin, Center.Y), FVector2D(Margin, Top), GetPanelSide(Top), GetPanelSide(FMath::Max(Center.Y - Offset, Top)),
		GetPanelSide(FMath::Min(Center.Y + Offset, Bottom)), GetPanelSide(Bottom), FVector2D(Margin, Bottom) };
}

TArray<FVector2D> FInventoryScreenLayout::MakeLeftPanel(const float Top, const float Bottom) const
{
	const float Margin = UInventoryUISettings::Get().ScreenMargin;
	const bool bUpper = Bottom <= Center.Y;
	const float Outer = bUpper ? Top : Bottom;
	const float Inner = bUpper ? Bottom : Top;
	const float Offset = GetBendOffset();
	const float Bend = bUpper ? FMath::Clamp(Center.Y - Offset, Top, Bottom) : FMath::Clamp(Center.Y + Offset, Top, Bottom);

	TArray<FVector2D> Points = {FVector2D(Margin, Outer), GetPanelSide(Outer), GetPanelSide(Bend), FVector2D(PanelRight, Inner), FVector2D(Margin, Inner)};
	if (!bUpper)
	{
		InventoryScreenLayout::Flip(Points); // clockwise for both
	}
	return Points;
}

FInventoryScreenLayout FInventoryScreenLayout::Make(const FVector2D& Size, const int32 GridRadius, const bool bContainer)
{
	using namespace InventoryScreenLayout;
	const UInventoryUISettings& Settings = UInventoryUISettings::Get();
	const float Margin = Settings.ScreenMargin;
	const float Gap = Settings.PanelGap;
	const float Padding = Settings.PanelPadding;
	const FVector2D TakeAllSize = Settings.TakeAllSize;
	FInventoryScreenLayout Out;
	Out.ScreenSize = Size;
	const float Bottom = Size.Y - Margin - Settings.HintsHeight;
	const FVector2D Available(Size.X - 2.f * (Margin + Settings.MinPanelWidth + Gap), Bottom - Margin);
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
	const FSlateRect WholeContent(UpperContent.Left, UpperContent.Top, UpperContent.Right, LowerContent.Bottom);
	Set(EInventoryPanel::Item, bContainer ? Upper : Out.MakeWholeLeftPanel(Margin, Bottom - HalfGap), bContainer ? UpperContent : WholeContent);
	Set(EInventoryPanel::Container, Lower, LowerContent);
	Set(EInventoryPanel::Character, MirrorX(Upper, Size.X), MirrorX(UpperContent, Size.X));
	Set(EInventoryPanel::Stats, MirrorX(Lower, Size.X), MirrorX(LowerContent, Size.X));

	// Against the slanted side, where the panel is wider than its content.
	const float Top = LowerContent.Bottom - TakeAllSize.Y;
	const float Right = FMath::Max(Out.GetLeftSide(Top) - Padding, LowerContent.Right + Padding + TakeAllSize.X);
	Out.TakeAll = FSlateRect(Right - TakeAllSize.X, Top, Right, LowerContent.Bottom);
	return Out;
}
