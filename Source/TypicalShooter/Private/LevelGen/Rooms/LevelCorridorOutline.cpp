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

	/** Middle of face Face: between corners Face - 1 and Face. */
	FVector2D FaceMiddle(const int32 Face)
	{
		return (LevelCorridorOutline::GetCorner(Face - 1) + LevelCorridorOutline::GetCorner(Face)) * 0.5;
	}

	/** Corner Corner lies between faces Corner and Corner + 1: unused when both are closed. */
	bool IsUnused(const int32 OpenMask, const int32 Corner)
	{
		return !((OpenMask >> HexFaces::Wrap(Corner)) & 1) && !((OpenMask >> HexFaces::Wrap(Corner + 1)) & 1);
	}

	/** The chord from corner Corner - 1 to Corner + 1: cuts off exactly Corner. */
	FLevelChamfer CutCorner(const int32 Corner)
	{
		return {LevelCorridorOutline::GetCorner(Corner - 1), LevelCorridorOutline::GetCorner(Corner + 1)};
	}

	/**
	 * Chamfers of a run of Length unused corners from First (counter-clockwise), at most one corner each: one corner -
	 * cut it; two - two half cuts meeting in the middle of the face between them (symmetric, one corner of area); three or
	 * four - cut the first and the last.
	 */
	void CutRun(const int32 First, const int32 Length, TArray<FLevelChamfer>& OutChamfers)
	{
		const int32 Last = First + Length - 1;
		if (Last == First)
		{
			OutChamfers.Add(CutCorner(First));
		}
		else if (Last == First + 1)
		{
			const FVector2D Middle = FaceMiddle(Last);
			OutChamfers.Add({LevelCorridorOutline::GetCorner(First - 1), Middle, ELevelChamferKind::Half});
			OutChamfers.Add({Middle, LevelCorridorOutline::GetCorner(Last + 1), ELevelChamferKind::Half});
		}
		else
		{
			OutChamfers.Add(CutCorner(First));
			OutChamfers.Add(CutCorner(Last));
		}
	}
}

namespace LevelCorridorOutline
{
	double GetLength(const ELevelChamferKind Kind)
	{
		// All chamfers of a kind are as long: the first one any corridor cell has.
		for (int32 Mask = 1; Mask < HexFaces::AllFaces; ++Mask)
		{
			for (const FLevelChamfer& Chamfer : GetChamfers(Mask))
			{
				if (Chamfer.Kind == Kind)
				{
					return (Chamfer.End - Chamfer.Start).Size();
				}
			}
		}
		return 0.0;
	}

	FVector2D GetCorner(const int32 Index)
	{
		const double Yaw = FMath::DegreesToRadians(HexFaces::StepDegrees * Index + HexFaces::StepDegrees / 2.0);
		return FVector2D(FMath::Cos(Yaw), FMath::Sin(Yaw));
	}

	TArray<FLevelChamfer> GetChamfers(const int32 OpenMask)
	{
		const int32 Open = LevelCorridorOutlineImpl::CountOpen(OpenMask & HexFaces::AllFaces);
		if (Open == 0 || Open == HexFaces::Num)
		{
			return {};
		}
		const int32 Mask = OpenMask & HexFaces::AllFaces;
		// Start the walk right after a used corner, so a run never wraps past the start.
		int32 Start = 0;
		while (LevelCorridorOutlineImpl::IsUnused(Mask, Start))
		{
			++Start;
		}
		TArray<FLevelChamfer> Chamfers;
		for (int32 Step = 1; Step <= HexFaces::Num; ++Step)
		{
			const int32 Corner = Start + Step;
			if (!LevelCorridorOutlineImpl::IsUnused(Mask, Corner) || LevelCorridorOutlineImpl::IsUnused(Mask, Corner - 1))
			{
				continue;
			}
			int32 Length = 1;
			while (LevelCorridorOutlineImpl::IsUnused(Mask, Corner + Length))
			{
				++Length;
			}
			LevelCorridorOutlineImpl::CutRun(HexFaces::Wrap(Corner), Length, Chamfers);
		}
		return Chamfers;
	}
}
