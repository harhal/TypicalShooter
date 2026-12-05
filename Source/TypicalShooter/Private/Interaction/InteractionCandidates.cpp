#include "Interaction/InteractionCandidates.h"

#include "Algo/StableSort.h"

namespace InteractionCandidates
{
	namespace
	{
		/** Angle between the view direction and the direction to Location, 0..1 of 180 degrees. */
		float NormalizedAngle(const FSortParams& Params, const FVector& ToLocation)
		{
			const FVector Direction = ToLocation.GetSafeNormal();
			const FVector View = Params.ViewDirection.GetSafeNormal();
			if (Direction.IsZero() || View.IsZero())
			{
				return 0.f;
			}
			const double Cos = FMath::Clamp(FVector::DotProduct(View, Direction), -1.0, 1.0);
			return static_cast<float>(FMath::Acos(Cos) / UE_DOUBLE_PI);
		}
	}

	float Score(const FSortParams& Params, const FVector& Location)
	{
		const FVector ToLocation = Location - Params.ViewLocation;
		const float Distance = Params.Range > UE_KINDA_SMALL_NUMBER ? ToLocation.Size() / Params.Range : 0.f;
		return Params.DistanceWeight * Distance + Params.AngleWeight * NormalizedAngle(Params, ToLocation);
	}

	TArray<int32> SortOrder(const FSortParams& Params, const TArray<FVector>& Locations)
	{
		TArray<float> Scores;
		TArray<int32> Order;
		Scores.Reserve(Locations.Num());
		Order.Reserve(Locations.Num());
		for (int32 Index = 0; Index < Locations.Num(); ++Index)
		{
			Scores.Add(Score(Params, Locations[Index]));
			Order.Add(Index);
		}
		Algo::StableSortBy(Order, [&Scores](const int32 Index) { return Scores[Index]; });
		return Order;
	}
}
