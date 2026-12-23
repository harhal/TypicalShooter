#include "LevelGen/Tiles/LevelTilePreviewCore.h"

#include "Components/LineBatchComponent.h"
#include "Hex/HexFaces.h"
#include "LevelGen/LevelGeometry.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"

namespace LevelTilePreviewCorePrivate
{
	FVector GetCorner(const FLevelRoomGeometry& Geometry, const FLevelCell& Cell, const int32 Index, const double Scale)
	{
		const double Circumradius = Geometry.TileSize / UE_SQRT_3;
		return Geometry.GetCellLocation(Cell) + FVector(LevelCorridorOutline::GetCorner(Index) * Circumradius * Scale, ULevelTilePreviewSettings::Get().CellLift);
	}

	void AddFill(const FLevelRoomGeometry& Geometry, const FLevelPlacedTileCell& Cell, const FTransform& Origin, ULineBatchComponent& Lines)
	{
		const ULevelTilePreviewSettings& Settings = ULevelTilePreviewSettings::Get();
		TArray<FVector> Verts = {Origin.TransformPosition(Geometry.GetCellLocation(Cell.Cell) + FVector(0.0, 0.0, Settings.CellLift))};
		TArray<int32> Indices;
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			Verts.Add(Origin.TransformPosition(GetCorner(Geometry, Cell.Cell, Index, Settings.CellFillScale)));
			// Both windings: the fill shows from above and below.
			Indices.Append({0, 1 + Index, 1 + (Index + 1) % HexFaces::Num, 0, 1 + (Index + 1) % HexFaces::Num, 1 + Index});
		}
		Lines.DrawMesh(Verts, Indices, LevelTileCells::GetColor(Cell.Role).ToFColor(true), SDPG_World, 0.f);
	}

	void AddOutline(const FLevelRoomGeometry& Geometry, const FLevelPlacedTileCell& Cell, const FTransform& Origin, TArray<FBatchedLine>& Out)
	{
		const FLinearColor Color = LevelTileCells::GetColor(Cell.Role);
		for (int32 Index = 0; Index < HexFaces::Num; ++Index)
		{
			Out.Emplace(Origin.TransformPosition(GetCorner(Geometry, Cell.Cell, Index, 1.0)),
				Origin.TransformPosition(GetCorner(Geometry, Cell.Cell, (Index + 1) % HexFaces::Num, 1.0)), Color, 0.f, ULevelTilePreviewSettings::Get().CellOutlineThickness, SDPG_Foreground);
		}
	}
}

FTransform LevelTilePreviewCore::GetTransform(const FLevelRoomGeometry& Geometry, const int32 Rotation)
{
	const FRotator Yaw(0.f, FLevelGeometry::GetFaceYaw(HexFaces::FromIndex(Rotation)), 0.f);
	return FTransform(Yaw, Geometry.GetCellLocation(FLevelCell(0, 0, 0)));
}

void LevelTilePreviewCore::DrawCells(const FLevelRoomGeometry& Geometry, const TArray<FLevelPlacedTileCell>& Cells, const FTransform& Origin,
	ULineBatchComponent& Lines)
{
	using namespace LevelTilePreviewCorePrivate;
	TArray<FBatchedLine> Outlines;
	for (const FLevelPlacedTileCell& Cell : Cells)
	{
		AddFill(Geometry, Cell, Origin, Lines);
		AddOutline(Geometry, Cell, Origin, Outlines);
	}
	Lines.DrawLines(Outlines);
}
