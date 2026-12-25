#include "LevelGen/Tiles/LevelTilePreviewLines.h"

#include "Components/LineBatchComponent.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTilePreviewCore.h"
#include "LevelGen/Tiles/LevelTilePreviewPiece.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"

namespace LevelTilePreviewLinesPrivate
{
	ELevelTileRole GetRole(const ALevelTileActor* Tile)
	{
		return Tile ? Tile->TileRole : ELevelTileRole::Floor;
	}

	void Add(TArray<FBatchedLine>& Out, const FTransform& Frame, const FVector& Start, const FVector& End, const FLinearColor& Color)
	{
		Out.Emplace(Frame.TransformPosition(Start), Frame.TransformPosition(End), Color, 0.f /* lifetime: until rebuilt */, ULevelTilePreviewSettings::Get().LineThickness, SDPG_Foreground);
	}

	void AddAll(TArray<FBatchedLine>& Out, const FTransform& Frame, const TArray<TPair<FVector, FVector>>& Lines, const FLinearColor& Color)
	{
		for (const TPair<FVector, FVector>& Line : Lines)
		{
			Add(Out, Frame, Line.Key, Line.Value, Color);
		}
	}

	/** The twelve edges of Box placed by Frame. */
	void AddBox(TArray<FBatchedLine>& Out, const FTransform& Frame, const FBox& Box, const FLinearColor& Color)
	{
		const FVector& A = Box.Min;
		const FVector& B = Box.Max;
		for (const double Z : {A.Z, B.Z})
		{
			for (const double Y : {A.Y, B.Y})
			{
				Add(Out, Frame, FVector(A.X, Y, Z), FVector(B.X, Y, Z), Color);
			}
			for (const double X : {A.X, B.X})
			{
				Add(Out, Frame, FVector(X, A.Y, Z), FVector(X, B.Y, Z), Color);
			}
		}
		for (const double X : {A.X, B.X})
		{
			for (const double Y : {A.Y, B.Y})
			{
				Add(Out, Frame, FVector(X, Y, A.Z), FVector(X, Y, B.Z), Color);
			}
		}
	}

	void AddArrow(TArray<FBatchedLine>& Out, const FTransform& Frame)
	{
		const FTransform Unscaled(Frame.GetRotation(), Frame.GetLocation());
		const ULevelTilePreviewSettings& Settings = ULevelTilePreviewSettings::Get();
		const FVector Tip(Settings.ArrowLength, 0.0, 0.0);
		Add(Out, Unscaled, FVector::ZeroVector, Tip, Settings.FrontColor);
		Add(Out, Unscaled, Tip, Tip + FVector(-Settings.ArrowHead.X, Settings.ArrowHead.Y, 0.0), Settings.FrontColor);
		Add(Out, Unscaled, Tip, Tip + FVector(-Settings.ArrowHead.X, -Settings.ArrowHead.Y, 0.0), Settings.FrontColor);
	}
}

FTransform LevelTilePreviewLines::GetPlacement(const ALevelTileActor* Tile, const FLevelTilePreviewView& View, const FLevelRoomGeometry& Geometry)
{
	if (Cast<ALevelCellsTileActor>(Tile))
	{
		return LevelTilePreviewCore::GetTransform(Geometry, View.CoreRotation);
	}
	const ELevelTileRole Role = LevelTilePreviewLinesPrivate::GetRole(Tile);
	return LevelTilePreviewPiece::GetTransform(Geometry, Role, LevelTilePreviewPiece::Make(Role, View.RoomKind, View.Layers));
}

TArray<FLevelPlacedTileCell> LevelTilePreviewLines::GetCoreCells(const ALevelTileActor* Tile, const FLevelTilePreviewView& View)
{
	const ALevelCellsTileActor* Core = Cast<ALevelCellsTileActor>(Tile);
	return Core ? Core->GetPlacedCells(FLevelCell(0, 0, 0), View.CoreRotation) : TArray<FLevelPlacedTileCell>();
}

void LevelTilePreviewLines::Draw(const ALevelTileActor* Tile, const FLevelTilePreviewView& View, const FLevelRoomGeometry& Geometry,
	const FTransform& CellFrame, const bool bError, ULineBatchComponent& Lines)
{
	using namespace LevelTilePreviewLinesPrivate;
	const ELevelTileRole Role = GetRole(Tile);
	TArray<TPair<FVector, FVector>> Cell, Neighbors, Face;
	LevelTilePreviewPiece::AddCellLines(Geometry, Role, LevelTilePreviewPiece::Make(Role, View.RoomKind, View.Layers), Cell, Neighbors, Face);
	const FTransform TileFrame = GetPlacement(Tile, View, Geometry) * CellFrame;
	const ULevelTilePreviewSettings& Settings = ULevelTilePreviewSettings::Get();
	TArray<FBatchedLine> Batch;
	AddAll(Batch, CellFrame, Neighbors, Settings.NeighborColor);
	AddAll(Batch, CellFrame, Cell, Settings.CellColor);
	AddAll(Batch, CellFrame, Face, Settings.FaceColor);
	AddArrow(Batch, TileFrame);
	const FBox Envelope = Tile ? LevelTileEnvelope::GetFor(*Tile, Geometry) : LevelTileEnvelope::Get(Role, Geometry);
	AddBox(Batch, TileFrame, Envelope, bError ? Settings.ErrorColor : Settings.ValidColor);
	Lines.Flush();
	Lines.DrawLines(Batch);
	LevelTilePreviewCore::DrawCells(Geometry, GetCoreCells(Tile, View), CellFrame, Lines);
}
