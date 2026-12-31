#include "ItemAbilities/DodgePath.h"

TOptional<DodgePath::FSpan> DodgePath::FindSpan(const FVector& Offset, const FVector& Direction, const double Radius, const double HalfHeight)
{
	const double Along = Offset | Direction;
	const double HalfSquared = FMath::Square(Radius) - (Offset - Along * Direction).SizeSquared2D();
	if (HalfSquared <= 0.0 || FMath::Abs(Offset.Z) >= HalfHeight)
	{
		return {};
	}
	const double Half = FMath::Sqrt(HalfSquared);
	return Along + Half > 0.0 ? FSpan{ Along - Half, Along + Half } : TOptional<FSpan>();
}

double DodgePath::FindEnd(TArray<FSpan> Spans, const double Wanted, const double Room)
{
	Spans.Sort([](const FSpan& A, const FSpan& B) { return A.Enter < B.Enter; });
	const double End = FMath::Min(Wanted, Room);
	for (int32 Index = 0; Index < Spans.Num();)
	{
		// Those who stand so close that there is no place between them are one.
		FSpan Group = Spans[Index++];
		while (Spans.IsValidIndex(Index) && Spans[Index].Enter < Group.Exit)
		{
			Group.Exit = FMath::Max(Group.Exit, Spans[Index++].Exit);
		}
		if (End > Group.Enter && End < Group.Exit)
		{
			return Group.Exit <= Room ? Group.Exit : FMath::Max(Group.Enter, 0.0);
		}
	}
	return Wanted; // a wall stops the dash by itself
}
