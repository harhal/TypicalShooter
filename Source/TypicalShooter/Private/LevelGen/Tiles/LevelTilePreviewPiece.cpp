// The piece a tile preview shows a role on (LevelTiles R7).

#include "LevelGen/Tiles/LevelTilePreviewPiece.h"

#include "LevelGen/Rooms/LevelPieceSpawner.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"

namespace LevelTilePreviewPiecePrivate
{
	using FLines = TArray<TPair<FVector, FVector>>;

	FVector GetCorner(const FLevelRoomGeometry& Geometry, const FLevelCell& Cell, const int32 Index)
	{
		return Geometry.GetCellLocation(Cell) + FVector(LevelCorridorOutline::GetCorner(Index) * (Geometry.TileSize / UE_SQRT_3), 0.0);
	}

	void AddHex(const FLevelRoomGeometry& Geometry, const FLevelCell& Cell, FLines& Out)
	{
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			Out.Emplace(GetCorner(Geometry, Cell, Index), GetCorner(Geometry, Cell, (Index + 1) % HexFaces::Num));
		}
	}

	/** A wall outline from A to B on the floor: two posts and the top. */
	void AddPanel(const FVector& A, const FVector& B, const double Height, FLines& Out)
	{
		const FVector Up(0.0, 0.0, Height);
		Out.Emplace(A, A + Up);
		Out.Emplace(B, B + Up);
		Out.Emplace(A + Up, B + Up);
		Out.Emplace(A, B);
	}

	/** The first chamfer of Kind any corridor cell has. */
	FLevelChamfer FindChamfer(const ELevelChamferKind Kind)
	{
		for (int32 Mask = 1; Mask < HexFaces::AllFaces; ++Mask)
		{
			for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(Mask))
			{
				if (Chamfer.Kind == Kind)
				{
					return Chamfer;
				}
			}
		}
		return FLevelChamfer();
	}

	bool IsChamferRole(const ELevelTileRole Role)
	{
		return Role == ELevelTileRole::ChamferCorner || Role == ELevelTileRole::ChamferHalf;
	}

	bool HasFace(const ELevelTileRole Role)
	{
		switch (Role)
		{
		case ELevelTileRole::Floor:
		case ELevelTileRole::Pillar:
		case ELevelTileRole::ElevatorCab:
		case ELevelTileRole::ShopOffer:
			return false;
		default:
			return !IsChamferRole(Role);
		}
	}
}

FLevelRoomPiece LevelTilePreviewPiece::Make(const ELevelTileRole Role, const ELevelRoomKind RoomKind, const int32 Layers)
{
	FLevelRoomPiece Piece;
	Piece.RoomKind = RoomKind;
	Piece.Dir = ELevelCellDir::Right;
	switch (Role)
	{
	case ELevelTileRole::Floor: Piece.Kind = ELevelRoomPieceKind::Floor; break;
	case ELevelTileRole::Elevator: Piece.Kind = ELevelRoomPieceKind::Ramp; break;
	case ELevelTileRole::Wall: Piece.Kind = ELevelRoomPieceKind::Wall; break;
	case ELevelTileRole::Cover: Piece.Kind = ELevelRoomPieceKind::Wall; break;
	case ELevelTileRole::Pillar:
	case ELevelTileRole::Core:
	case ELevelTileRole::SpawnPoint:
	case ELevelTileRole::RewardPoint:
	case ELevelTileRole::ElevatorCab:
	case ELevelTileRole::ShopOffer:
		Piece.Kind = ELevelRoomPieceKind::Floor; break;
	case ELevelTileRole::Doorway: Piece.Kind = ELevelRoomPieceKind::Doorway; Piece.Door = 0; break;
	case ELevelTileRole::Door:
	case ELevelTileRole::Exit: Piece.Kind = ELevelRoomPieceKind::Doorway; Piece.Door = 0; break;
	case ELevelTileRole::ChamferCorner:
	case ELevelTileRole::ChamferHalf:
		Piece.Kind = ELevelRoomPieceKind::Chamfer;
		Piece.Chamfer = LevelTilePreviewPiecePrivate::FindChamfer(Role == ELevelTileRole::ChamferHalf ? ELevelChamferKind::Half : ELevelChamferKind::Corner);
		Piece.Layers = FMath::Max(Layers, 1);
		break;
	}
	return Piece;
}

FTransform LevelTilePreviewPiece::GetTransform(const FLevelRoomGeometry& Geometry, const ELevelTileRole Role, const FLevelRoomPiece& Piece)
{
	return FLevelPieceSpawner::GetPieceTransform(Geometry, Piece);
}

void LevelTilePreviewPiece::AddCellLines(const FLevelRoomGeometry& Geometry, const ELevelTileRole Role, const FLevelRoomPiece& Piece,
	TArray<TPair<FVector, FVector>>& OutCell, TArray<TPair<FVector, FVector>>& OutNeighbors, TArray<TPair<FVector, FVector>>& OutFace)
{
	using namespace LevelTilePreviewPiecePrivate;
	AddHex(Geometry, Piece.Cell, OutCell);
	for (const FLevelCell& Neighbor : LevelCells::GetFaceNeighbors(Piece.Cell))
	{
		AddHex(Geometry, Neighbor, OutNeighbors);
	}
	const double Height = Geometry.LayerHeight * Piece.Layers;
	if (HasFace(Role))
	{
		// Face F lies between corners F - 1 and F.
		const int32 Face = static_cast<int32>(LevelCells::ToFace(Piece.Dir));
		AddPanel(GetCorner(Geometry, Piece.Cell, (Face + HexFaces::Num - 1) % HexFaces::Num), GetCorner(Geometry, Piece.Cell, Face), Height, OutFace);
	}
	else if (IsChamferRole(Role))
	{
		const double Circumradius = Geometry.TileSize / UE_SQRT_3;
		const FVector Center = Geometry.GetCellLocation(Piece.Cell);
		AddPanel(Center + FVector(Piece.Chamfer.Start * Circumradius, 0.0), Center + FVector(Piece.Chamfer.End * Circumradius, 0.0), Height, OutFace);
	}
}
