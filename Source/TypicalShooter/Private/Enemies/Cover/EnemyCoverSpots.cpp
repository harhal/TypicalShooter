#include "Enemies/Cover/EnemyCoverSpots.h"

#include "LevelGen/Rooms/LevelCover.h"

namespace EnemyCoverSpots::Private
{
	/** A spot in the cover's local space: Offset from the centre, Normal away from the cover, peek points. */
	FEnemyCoverSpot Local(const FVector& Offset, const FVector& Normal, const bool bLow)
	{
		FEnemyCoverSpot Spot;
		Spot.Location = Offset;
		Spot.Normal = Normal;
		Spot.bLow = bLow;
		return Spot;
	}

	FEnemyCoverSpot ToWorld(FEnemyCoverSpot Spot, const FTransform& Transform)
	{
		Spot.Location = Transform.TransformPosition(Spot.Location);
		Spot.Normal = Transform.TransformVectorNoScale(Spot.Normal).GetSafeNormal2D();
		for (FVector& Peek : Spot.PeekPoints)
		{
			Peek = Transform.TransformPosition(Peek);
		}
		return Spot;
	}

	/** Half slab: spots spread along it on both sides; peek = stand up in place. */
	void AddHalfSlab(const FEnemyCoverShape& Shape, const FEnemyCoverSpotSettings& Settings, TArray<FEnemyCoverSpot>& Out)
	{
		const int32 Count = FMath::Max(1, FMath::FloorToInt(Shape.Length / Settings.SpotSpacing));
		const float Depth = 0.5f * Shape.Thickness + Settings.StandOff;
		for (const float Side : {1.f, -1.f})
		{
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Y = Shape.Length * ((Index + 0.5f) / Count - 0.5f);
				FEnemyCoverSpot Spot = Local(FVector(Side * Depth, Y, 0.f), FVector(Side, 0.f, 0.f), true);
				Spot.PeekPoints.Add(Spot.Location);
				Out.Add(Spot);
			}
		}
	}

	/** Full slab: a spot at each end on both sides; peek = a step past that end. */
	void AddFullSlab(const FEnemyCoverShape& Shape, const FEnemyCoverSpotSettings& Settings, TArray<FEnemyCoverSpot>& Out)
	{
		const float Depth = 0.5f * Shape.Thickness + Settings.StandOff;
		const float HalfLength = 0.5f * Shape.Length;
		for (const float Side : {1.f, -1.f})
		{
			for (const float End : {1.f, -1.f})
			{
				const float Y = End * FMath::Max(0.f, HalfLength - Settings.StandOff);
				FEnemyCoverSpot Spot = Local(FVector(Side * Depth, Y, 0.f), FVector(Side, 0.f, 0.f), false);
				Spot.PeekPoints.Add(FVector(Side * Depth, End * (HalfLength + Settings.PeekStep), 0.f));
				Out.Add(Spot);
			}
		}
	}

	/** Corner: one spot inside it, on its bisector (+X), clear of both walls; peek past the far end of either wall. */
	void AddCorner(const FEnemyCoverShape& Shape, const FEnemyCoverSpotSettings& Settings, TArray<FEnemyCoverSpot>& Out)
	{
		const float Clear = 0.5f * Shape.Thickness + Settings.StandOff;
		// A wall at 60° off the bisector: a point on it at R is R sin(60°) away from the wall.
		FEnemyCoverSpot Spot = Local(FVector(Clear / (0.5f * UE_SQRT_3), 0.f, 0.f), FVector(1.f, 0.f, 0.f), false);
		for (const float Side : {1.f, -1.f})
		{
			const FVector Along(FMath::Cos(FMath::DegreesToRadians(60.f * Side)), FMath::Sin(FMath::DegreesToRadians(60.f * Side)), 0.f);
			// Square to the wall, towards the bisector.
			const FVector In(FMath::Cos(FMath::DegreesToRadians(-30.f * Side)), FMath::Sin(FMath::DegreesToRadians(-30.f * Side)), 0.f);
			Spot.PeekPoints.Add(Along * (Shape.Length + Settings.PeekStep) + In * Clear);
		}
		Out.Add(Spot);
	}

	/** Pillar: a spot in the middle of each side; peek past either edge. */
	void AddPillar(const FEnemyCoverShape& Shape, const FEnemyCoverSpotSettings& Settings, TArray<FEnemyCoverSpot>& Out)
	{
		const float Half = 0.5f * Shape.PillarSize;
		for (const FVector& Normal : {FVector(1.f, 0.f, 0.f), FVector(-1.f, 0.f, 0.f), FVector(0.f, 1.f, 0.f), FVector(0.f, -1.f, 0.f)})
		{
			const FVector Tangent(-Normal.Y, Normal.X, 0.f);
			FEnemyCoverSpot Spot = Local(Normal * (Half + Settings.StandOff), Normal, false);
			for (const float Edge : {1.f, -1.f})
			{
				Spot.PeekPoints.Add(Spot.Location + Tangent * Edge * (Half + Settings.PeekStep));
			}
			Out.Add(Spot);
		}
	}
}

TArray<FEnemyCoverSpot> EnemyCoverSpots::Build(const FEnemyCoverShape& Shape, const FEnemyCoverSpotSettings& Settings)
{
	TArray<FEnemyCoverSpot> Spots;
	if (Shape.bPillar)
	{
		Private::AddPillar(Shape, Settings, Spots);
	}
	else if (Shape.bCorner)
	{
		Private::AddCorner(Shape, Settings, Spots);
	}
	else if (Shape.bLow)
	{
		Private::AddHalfSlab(Shape, Settings, Spots);
	}
	else
	{
		Private::AddFullSlab(Shape, Settings, Spots);
	}
	for (FEnemyCoverSpot& Spot : Spots)
	{
		Spot = Private::ToWorld(Spot, Shape.Transform);
	}
	return Spots;
}

FEnemyCoverShape EnemyCoverSpots::ShapeOf(const ALevelCover& Cover)
{
	const ELevelCoverKind Kind = Cover.GetKind();
	FEnemyCoverShape Shape;
	Shape.Transform = FTransform(Cover.GetActorRotation(), Cover.GetActorLocation());
	Shape.bPillar = Kind == ELevelCoverKind::Pillar;
	Shape.bCorner = Kind == ELevelCoverKind::Corner;
	// By height: half cover stands full height while there is no crouching (TileOccupancy R6).
	Shape.bLow = !Shape.bPillar && !Shape.bCorner && Cover.IsLow();
	Shape.Thickness = Cover.Thickness;
	// A corner's walls are half the slab length each (TileOccupancy R8).
	Shape.Length = Shape.bCorner ? Cover.Length * 0.5f : Cover.Length;
	Shape.PillarSize = Cover.PillarSize;
	return Shape;
}

TArray<FEnemyCoverSpot> EnemyCoverSpots::FromCover(const ALevelCover& Cover, const FEnemyCoverSpotSettings& Settings)
{
	return Cover.IsBroken() ? TArray<FEnemyCoverSpot>() : Build(ShapeOf(Cover), Settings);
}
