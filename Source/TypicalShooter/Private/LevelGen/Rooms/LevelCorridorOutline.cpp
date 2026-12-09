#include "LevelGen/Rooms/LevelCorridorOutline.h"

#include "Hex/HexFaces.h"

namespace LevelCorridorOutlineImpl
{
	int32 CountOpen(const int32 OpenMask)
	{
		int32 Count = 0;
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			Count += (OpenMask >> Face) & 1;
		}
		return Count;
	}

	/** A strip from the only open face to the centre: walls along its sides and across its end. */
	TArray<FLevelChamfer> DeadEnd(const int32 Face)
	{
		const double Yaw = FMath::DegreesToRadians(60.0 * Face);
		const FVector2D Inward = -FVector2D(FMath::Cos(Yaw), FMath::Sin(Yaw)) * (UE_SQRT_3 / 2.0);
		const FVector2D Left = LevelCorridorOutline::GetCorner(Face);
		const FVector2D Right = LevelCorridorOutline::GetCorner(Face - 1);
		return {{Left, Left + Inward}, {Left + Inward, Right + Inward}, {Right + Inward, Right}};
	}

	/** Edges of the hull of the open faces' corners that skip at least one corner (hull corners in counter-clockwise order). */
	TArray<FLevelChamfer> HullChords(const int32 OpenMask)
	{
		TArray<int32> Corners;
		for (int32 Corner = 0; Corner < HexFaces::Num; ++Corner)
		{
			const bool bFaceBefore = (OpenMask >> Corner) & 1;
			const bool bFaceAfter = (OpenMask >> ((Corner + 1) % HexFaces::Num)) & 1;
			if (bFaceBefore || bFaceAfter)
			{
				Corners.Add(Corner);
			}
		}
		TArray<FLevelChamfer> Chamfers;
		for (int32 Index = 0; Index < Corners.Num(); ++Index)
		{
			const int32 From = Corners[Index];
			const int32 To = Corners[(Index + 1) % Corners.Num()];
			if ((To - From + HexFaces::Num) % HexFaces::Num > 1)
			{
				Chamfers.Add({LevelCorridorOutline::GetCorner(From), LevelCorridorOutline::GetCorner(To)});
			}
		}
		return Chamfers;
	}
}

namespace LevelCorridorOutline
{
	FVector2D GetCorner(const int32 Index)
	{
		const double Yaw = FMath::DegreesToRadians(60.0 * Index + 30.0);
		return FVector2D(FMath::Cos(Yaw), FMath::Sin(Yaw));
	}

	TArray<FLevelChamfer> GetChamfers(const int32 OpenMask)
	{
		const int32 Open = LevelCorridorOutlineImpl::CountOpen(OpenMask & HexFaces::AllFaces);
		if (Open == 0 || Open == HexFaces::Num)
		{
			return {};
		}
		if (Open == 1)
		{
			return LevelCorridorOutlineImpl::DeadEnd(FMath::CountTrailingZeros(static_cast<uint32>(OpenMask)));
		}
		return LevelCorridorOutlineImpl::HullChords(OpenMask & HexFaces::AllFaces);
	}
}
