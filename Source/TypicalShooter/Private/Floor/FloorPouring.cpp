#include "Floor/FloorPouring.h"

FloorPouring::FResult FloorPouring::Pour(const TConstArrayView<FLying> Lying, const FVector& At, const float Amount, const float MergeDistance)
{
	FResult Result;
	Result.Added.Init(0.f, Lying.Num());
	Result.Left = FMath::Max(0.f, Amount);

	TArray<int32> Near;
	for (int32 Index = 0; Index < Lying.Num(); ++Index)
	{
		if (FVector::Dist(Lying[Index].Location, At) <= MergeDistance)
		{
			Near.Add(Index);
		}
	}
	Result.bSomeNear = !Near.IsEmpty();
	Near.StableSort([&](const int32 A, const int32 B)
	{
		return FVector::DistSquared(Lying[A].Location, At) < FVector::DistSquared(Lying[B].Location, At);
	});
	for (const int32 Index : Near)
	{
		Result.Added[Index] = FMath::Clamp(1.f - Lying[Index].Amount, 0.f, Result.Left);
		Result.Left -= Result.Added[Index];
	}
	return Result;
}
