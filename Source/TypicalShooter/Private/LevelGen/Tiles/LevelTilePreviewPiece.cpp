// The piece a tile preview shows a role on (LevelTiles R7).

#include "LevelGen/Tiles/LevelTilePreviewPiece.h"

#include "LevelGen/Rooms/LevelCorridorDecor.h"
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
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Out.Emplace(GetCorner(Geometry, Cell, Index), GetCorner(Geometry, Cell, (Index + 1) % 6));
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

	bool IsChamferRole(const ELevelTileRole Role)
	{
		return Role == ELevelTileRole::Chamfer || Role == ELevelTileRole::Niche;
	}

	bool HasFace(const ELevelTileRole Role)
	{
		return Role != ELevelTileRole::Floor && Role != ELevelTileRole::Grate && Role != ELevelTileRole::Pillar && !IsChamferRole(Role);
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
	case ELevelTileRole::Grate: Piece.Kind = ELevelRoomPieceKind::Grate; break;
	case ELevelTileRole::Ramp: Piece.Kind = ELevelRoomPieceKind::Ramp; break;
	case ELevelTileRole::Wall:
	case ELevelTileRole::WallNiche:
	case ELevelTileRole::Decor:
	case ELevelTileRole::CornerDecor:
		Piece.Kind = ELevelRoomPieceKind::Wall; break;
	case ELevelTileRole::Pillar:
	case ELevelTileRole::Core:
	case ELevelTileRole::SpawnPoint:
	case ELevelTileRole::RewardPoint:
		Piece.Kind = ELevelRoomPieceKind::Floor; break;
	case ELevelTileRole::Railing: Piece.Kind = ELevelRoomPieceKind::Railing; break;
	case ELevelTileRole::Doorway: Piece.Kind = ELevelRoomPieceKind::Doorway; Piece.Door = 0; break;
	case ELevelTileRole::Stripe: Piece.Kind = ELevelRoomPieceKind::Stripe; break;
	case ELevelTileRole::DoorStripe: Piece.Kind = ELevelRoomPieceKind::Stripe; Piece.Door = 0; break;
	case ELevelTileRole::Chamfer:
	case ELevelTileRole::Niche:
		Piece.Kind = ELevelRoomPieceKind::Chamfer;
		// A straight corridor through faces 0 and 3: its chamfers run the length of the cell.
		Piece.Chamfer = LevelCorridorOutline::GetChamfers((1 << 0) | (1 << 3))[0];
		Piece.Layers = FMath::Clamp(Layers, 1, 2);
		break;
	}
	return Piece;
}

FTransform LevelTilePreviewPiece::GetTransform(const FLevelRoomGeometry& Geometry, const ELevelTileRole Role, const FLevelRoomPiece& Piece)
{
	if (Role == ELevelTileRole::Niche)
	{
		return FLevelPieceSpawner::GetNicheTransform(Geometry, Piece, FLevelCorridorDecorSlot());
	}
	if (Role == ELevelTileRole::Decor)
	{
		FTransform Transform = Geometry.GetFaceTransform(Piece.Cell, Piece.Dir);
		Transform.SetLocation(FMath::Lerp(Geometry.GetCellLocation(Piece.Cell), Transform.GetLocation(), static_cast<double>(LevelTileEnvelope::DecorWallShare)));
		return Transform;
	}
	if (Role == ELevelTileRole::CornerDecor)
	{
		// The corner between the piece's face and the next one.
		FTransform Transform = Geometry.GetCornerTransform(Piece.Cell, static_cast<int32>(LevelCells::ToFace(Piece.Dir)));
		Transform.SetLocation(FMath::Lerp(Geometry.GetCellLocation(Piece.Cell), Transform.GetLocation(), static_cast<double>(LevelTileEnvelope::DecorWallShare)));
		return Transform;
	}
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
		AddPanel(GetCorner(Geometry, Piece.Cell, (Face + 5) % 6), GetCorner(Geometry, Piece.Cell, Face), Height, OutFace);
	}
	else if (IsChamferRole(Role))
	{
		const double Circumradius = Geometry.TileSize / UE_SQRT_3;
		const FVector Center = Geometry.GetCellLocation(Piece.Cell);
		AddPanel(Center + FVector(Piece.Chamfer.Start * Circumradius, 0.0), Center + FVector(Piece.Chamfer.End * Circumradius, 0.0), Height, OutFace);
	}
}
