#include "LevelGen/Rooms/LevelCorridorDecor.h"

namespace LevelCorridorDecor
{
	TArray<FLevelCorridorDecorSlot> PickSlots(const TArray<FLevelRoomPiece>& Pieces, const int32 Seed, const float Share,
		const int32 PrefabCount, const double MinLength)
	{
		TArray<FLevelCorridorDecorSlot> Slots;
		if (PrefabCount <= 0 || Share <= 0.f)
		{
			return Slots;
		}
		FRandomStream Random(HashCombine(GetTypeHash(Seed), GetTypeHash(FStringView(TEXT("LevelCorridorDecor")))));
		for (int32 Index = 0; Index < Pieces.Num(); ++Index)
		{
			const FLevelRoomPiece& Piece = Pieces[Index];
			if (Piece.Kind != ELevelRoomPieceKind::Chamfer || Piece.Layers != 1 || (Piece.Chamfer.End - Piece.Chamfer.Start).Size() < MinLength)
			{
				continue;
			}
			// Both rolls for every chamfer: the stream does not depend on earlier outcomes.
			const bool bPicked = Random.FRand() < Share;
			const int32 Prefab = Random.RandRange(0, PrefabCount - 1);
			if (bPicked)
			{
				Slots.Add({Index, Prefab});
			}
		}
		return Slots;
	}

	TArray<FLevelChamfer> SplitAroundNiche(const FLevelChamfer& Chamfer, const double NicheWidth)
	{
		const FVector2D Along = Chamfer.End - Chamfer.Start;
		const double Length = Along.Size();
		if (NicheWidth >= Length)
		{
			return {};
		}
		const FVector2D Direction = Along / Length;
		const FVector2D Middle = (Chamfer.Start + Chamfer.End) * 0.5;
		const FVector2D HalfGap = Direction * (NicheWidth * 0.5);
		return {{Chamfer.Start, Middle - HalfGap}, {Middle + HalfGap, Chamfer.End}};
	}
}
