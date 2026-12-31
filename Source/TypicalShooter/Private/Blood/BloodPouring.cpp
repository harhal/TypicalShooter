#include "Blood/BloodPouring.h"

BloodPouring::FResult BloodPouring::Pour(const TConstArrayView<FPuddle> Puddles, const FVector& At, const float Portions, const float MergeDistance)
{
	FResult Result;
	Result.Added.Init(0.f, Puddles.Num());
	Result.Left = FMath::Max(0.f, Portions);

	TArray<int32> Near;
	for (int32 Index = 0; Index < Puddles.Num(); ++Index)
	{
		if (FVector::Dist(Puddles[Index].Location, At) <= MergeDistance)
		{
			Near.Add(Index);
		}
	}
	Result.bPuddleNear = !Near.IsEmpty();
	Near.StableSort([&](const int32 A, const int32 B)
	{
		return FVector::DistSquared(Puddles[A].Location, At) < FVector::DistSquared(Puddles[B].Location, At);
	});
	for (const int32 Index : Near)
	{
		Result.Added[Index] = FMath::Clamp(1.f - Puddles[Index].Portions, 0.f, Result.Left);
		Result.Left -= Result.Added[Index];
	}
	return Result;
}
