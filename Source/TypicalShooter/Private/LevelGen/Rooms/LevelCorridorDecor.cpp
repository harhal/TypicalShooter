#include "LevelGen/Rooms/LevelCorridorDecor.h"

#include "Hex/HexFaces.h"
#include "LevelGen/LevelSeeds.h"

namespace LevelCorridorDecorImpl
{
	/** Positions along a chamfer tried when looking for the deepest place of a niche. */
	constexpr int32 CenterSamples = 24;

	/** Away from the walkable (left) side of Chamfer. */
	FVector2D GetBack(const FLevelChamfer& Chamfer)
	{
		const FVector2D Along = (Chamfer.End - Chamfer.Start).GetSafeNormal();
		return FVector2D(Along.Y, -Along.X);
	}

	/** How far Point goes along Back before it leaves the hex (circumradius 1). */
	double GetReach(const FVector2D& Point, const FVector2D& Back)
	{
		const double Apothem = UE_SQRT_3 / 2.0;
		double Reach = TNumericLimits<double>::Max();
		for (int32 Face = 0; Face < HexFaces::Num; ++Face)
		{
			const double Yaw = FMath::DegreesToRadians(60.0 * Face);
			const FVector2D Normal(FMath::Cos(Yaw), FMath::Sin(Yaw));
			const double Towards = FVector2D::DotProduct(Back, Normal);
			if (Towards > UE_DOUBLE_KINDA_SMALL_NUMBER)
			{
				Reach = FMath::Min(Reach, (Apothem - FVector2D::DotProduct(Point, Normal)) / Towards);
			}
		}
		return FMath::Max(0.0, Reach);
	}

	/** Sizes a picked slot: the rolled size, else the smallest; false when even that does not fit. */
	bool Fit(const FLevelChamfer& Chamfer, const FLevelCorridorDecorRoll& Roll, const double RolledWidth, const double RolledDepth,
		FLevelCorridorDecorSlot& Slot)
	{
		for (const double Width : {RolledWidth, Roll.MinWidth})
		{
			const double HalfOuter = Width / 2.0 + Roll.WallThickness;
			const double Center = LevelCorridorDecor::FindNicheCenter(Chamfer, HalfOuter);
			const double Depth = FMath::Min(RolledDepth, LevelCorridorDecor::GetNicheRoom(Chamfer, HalfOuter, Center) - Roll.WallThickness);
			if (Depth >= Roll.MinDepth)
			{
				Slot.Width = Width;
				Slot.Depth = Depth;
				Slot.Center = Center;
				return true;
			}
		}
		return false;
	}
}

namespace LevelCorridorDecor
{
	TArray<FLevelCorridorDecorSlot> PickSlots(const TArray<FLevelRoomPiece>& Pieces, const int32 Seed, const FLevelCorridorDecorRoll& Roll)
	{
		TArray<FLevelCorridorDecorSlot> Slots;
		if (Roll.PrefabCount <= 0 || Roll.Share <= 0.f)
		{
			return Slots;
		}
		const double MinLength = GetMinLength(Roll);
		FRandomStream Random = LevelSeeds::MakeStream(Seed, TEXT("LevelCorridorDecor"));
		for (int32 Index = 0; Index < Pieces.Num(); ++Index)
		{
			const FLevelRoomPiece& Piece = Pieces[Index];
			if (Piece.Kind != ELevelRoomPieceKind::Chamfer || Piece.Layers != 1 || (Piece.Chamfer.End - Piece.Chamfer.Start).Size() < MinLength)
			{
				continue;
			}
			// All rolls for every chamfer: the stream does not depend on earlier outcomes.
			const bool bPicked = Random.FRand() < Roll.Share;
			FLevelCorridorDecorSlot Slot{Index, Random.RandRange(0, Roll.PrefabCount - 1)};
			const double Width = FMath::Lerp(Roll.MinWidth, Roll.MaxWidth, static_cast<double>(Random.FRand()));
			const double Depth = FMath::Lerp(Roll.MinDepth, Roll.MaxDepth, static_cast<double>(Random.FRand()));
			if (bPicked && LevelCorridorDecorImpl::Fit(Piece.Chamfer, Roll, Width, Depth, Slot))
			{
				Slots.Add(Slot);
			}
		}
		return Slots;
	}

	double GetMinLength(const FLevelCorridorDecorRoll& Roll)
	{
		return FMath::Max(Roll.MinWidth, Roll.MaxWidth) * 1.5;
	}

	double GetNicheRoom(const FLevelChamfer& Chamfer, const double HalfWidth, const double Center)
	{
		const FVector2D Along = (Chamfer.End - Chamfer.Start).GetSafeNormal();
		const FVector2D Middle = FMath::Lerp(Chamfer.Start, Chamfer.End, Center);
		const FVector2D Back = LevelCorridorDecorImpl::GetBack(Chamfer);
		return FMath::Min(LevelCorridorDecorImpl::GetReach(Middle - Along * HalfWidth, Back),
			LevelCorridorDecorImpl::GetReach(Middle + Along * HalfWidth, Back));
	}

	double FindNicheCenter(const FLevelChamfer& Chamfer, const double HalfWidth)
	{
		const double Length = (Chamfer.End - Chamfer.Start).Size();
		const double Low = FMath::Min(0.5, HalfWidth / FMath::Max(Length, UE_DOUBLE_KINDA_SMALL_NUMBER));
		const double High = 1.0 - Low;
		double Best = 0.5;
		double BestRoom = -1.0;
		for (int32 Sample = 0; Sample <= LevelCorridorDecorImpl::CenterSamples; ++Sample)
		{
			const double Center = FMath::Lerp(Low, High, static_cast<double>(Sample) / LevelCorridorDecorImpl::CenterSamples);
			const double Room = GetNicheRoom(Chamfer, HalfWidth, Center);
			// Ties go to the point nearest the middle (symmetric chamfers keep their niche centred).
			if (Room > BestRoom + 1e-9 || (FMath::IsNearlyEqual(Room, BestRoom, 1e-9) && FMath::Abs(Center - 0.5) < FMath::Abs(Best - 0.5)))
			{
				Best = Center;
				BestRoom = Room;
			}
		}
		return Best;
	}

	TArray<FLevelChamfer> SplitAroundNiche(const FLevelChamfer& Chamfer, const double NicheWidth, const double Center)
	{
		const FVector2D Along = Chamfer.End - Chamfer.Start;
		const double Length = Along.Size();
		if (NicheWidth >= Length)
		{
			return {};
		}
		const FVector2D Direction = Along / Length;
		const FVector2D Middle = FMath::Lerp(Chamfer.Start, Chamfer.End, Center);
		const FVector2D HalfGap = Direction * (NicheWidth * 0.5);
		return {{Chamfer.Start, Middle - HalfGap}, {Middle + HalfGap, Chamfer.End}};
	}
}
