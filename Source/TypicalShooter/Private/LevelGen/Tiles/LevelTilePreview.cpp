// A tile on a hex cell for the tile workshop map (LevelTiles R7).

#include "LevelGen/Tiles/LevelTilePreview.h"

#include "TypicalShooter.h"
#include "Components/ChildActorComponent.h"
#include "Components/LineBatchComponent.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/Rooms/LevelRoomsBiome.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelTilePreviewPiece.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace LevelTilePreviewPrivate
{
	const FLinearColor CellColor(0.9f, 0.9f, 0.9f);
	const FLinearColor NeighborColor(0.3f, 0.3f, 0.3f);
	const FLinearColor FaceColor(1.f, 0.8f, 0.f);
	const FLinearColor ArrowColor(1.f, 0.35f, 0.f);
	constexpr float Thickness = 2.f;
	constexpr double ArrowLength = 100.0;

	void Add(TArray<FBatchedLine>& Out, const FTransform& Frame, const FVector& Start, const FVector& End, const FLinearColor& Color)
	{
		Out.Emplace(Frame.TransformPosition(Start), Frame.TransformPosition(End), Color, 0.f /* lifetime: until rebuilt */, Thickness, SDPG_Foreground);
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
		auto Corner = [&Box](const int32 Bits)
		{
			return FVector(Bits & 1 ? Box.Max.X : Box.Min.X, Bits & 2 ? Box.Max.Y : Box.Min.Y, Bits & 4 ? Box.Max.Z : Box.Min.Z);
		};
		for (int32 Bits = 0; Bits < 8; ++Bits)
		{
			for (const int32 Axis : {1, 2, 4})
			{
				if (!(Bits & Axis))
				{
					Add(Out, Frame, Corner(Bits), Corner(Bits | Axis), Color);
				}
			}
		}
	}

	void AddArrow(TArray<FBatchedLine>& Out, const FTransform& Frame)
	{
		const FTransform Unscaled(Frame.GetRotation(), Frame.GetLocation());
		const FVector Tip(ArrowLength, 0.0, 0.0);
		Add(Out, Unscaled, FVector::ZeroVector, Tip, ArrowColor);
		Add(Out, Unscaled, Tip, Tip + FVector(-ArrowLength * 0.25, ArrowLength * 0.15, 0.0), ArrowColor);
		Add(Out, Unscaled, Tip, Tip + FVector(-ArrowLength * 0.25, -ArrowLength * 0.15, 0.0), ArrowColor);
	}

	FString Describe(const FLevelTileIssue& Issue)
	{
		return FString::Printf(TEXT("%s: %s"), Issue.Severity == ELevelTileIssueSeverity::Error ? TEXT("Error") : TEXT("Warning"), *Issue.Message);
	}
}

ALevelTilePreview::ALevelTilePreview()
{
	bIsEditorOnlyActor = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Prefab = CreateDefaultSubobject<UChildActorComponent>(TEXT("Prefab"));
	Prefab->SetupAttachment(RootComponent);
	Lines = CreateDefaultSubobject<ULineBatchComponent>(TEXT("Lines"));
	Lines->SetupAttachment(RootComponent);
	Lines->SetHiddenInGame(true);
}

void ALevelTilePreview::Validate()
{
	Rebuild();
	for (const FString& Issue : Issues)
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: %s"), Tile ? *Tile->GetName() : TEXT("Tile preview"), *Issue);
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("%s: %d issues"), Tile ? *Tile->GetName() : TEXT("Tile preview"), Issues.Num());
}

void ALevelTilePreview::NextVariant()
{
	if (!Set)
	{
		return;
	}
	const TObjectPtr<const ULevelTile>* First = Set->Tiles.FindByPredicate([](const ULevelTile* Candidate) { return Candidate != nullptr; });
	if (!Tile)
	{
		Tile = First ? *First : nullptr;
		Rebuild();
		return;
	}
	const ELevelTileRole TileRole = Tile->Role;
	const TArray<TObjectPtr<const ULevelTile>> Variants = Set->Tiles.FilterByPredicate([TileRole](const ULevelTile* Candidate)
	{
		return Candidate && Candidate->Role == TileRole;
	});
	if (!Variants.IsEmpty())
	{
		Tile = Variants[(Variants.IndexOfByKey(Tile) + 1) % Variants.Num()];
	}
	Rebuild();
}

void ALevelTilePreview::Rebuild()
{
	using namespace LevelTilePreviewPrivate;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const ELevelTileRole TileRole = Tile ? Tile->Role : ELevelTileRole::Floor;
	const FLevelRoomPiece Piece = LevelTilePreviewPiece::Make(TileRole, RoomKind, LayerCount);
	const FTransform Placement = LevelTilePreviewPiece::GetTransform(Geometry, TileRole, Piece);

	Prefab->SetRelativeTransform(Placement);
	Prefab->SetChildActorClass(Tile ? Tile->Prefab.LoadSynchronous() : nullptr);
	AActor* Shown = GetPrefabActor();
	if (ALevelGreyNiche* Niche = Cast<ALevelGreyNiche>(Shown))
	{
		const FLevelRoomsBiome Defaults;
		Niche->SetSize(Defaults.CorridorDecorMinWidth, Defaults.CorridorDecorMinDepth);
	}

	TArray<FLevelTileIssue> Found;
	if (Tile)
	{
		FLevelTileMeasure Measure = Shown ? LevelTileMeasure::MeasureActor(*Shown, Shown->GetActorTransform()) : FLevelTileMeasure();
		if (Shown)
		{
			// Points and slots from the class, as the builder reads them (LevelGenerationRules B4).
			Measure.Slots = LevelTriggerSlots::Collect(Shown->GetClass());
			Measure.Points = LevelTilePoints::Collect(Shown->GetClass());
		}
		Found = LevelTileValidation::Check(*Tile, Shown ? &Measure : nullptr, Geometry);
	}
	IssueList = Found;
	Issues.Reset();
	bool bError = false;
	for (const FLevelTileIssue& Issue : Found)
	{
		Issues.Add(Describe(Issue));
		bError |= Issue.Severity == ELevelTileIssueSeverity::Error;
	}

	TArray<TPair<FVector, FVector>> Cell, Neighbors, Face;
	LevelTilePreviewPiece::AddCellLines(Geometry, TileRole, Piece, Cell, Neighbors, Face);
	const FTransform Origin = GetActorTransform();
	TArray<FBatchedLine> Batch;
	AddAll(Batch, Origin, Neighbors, NeighborColor);
	AddAll(Batch, Origin, Cell, CellColor);
	AddAll(Batch, Origin, Face, FaceColor);
	AddArrow(Batch, Placement * Origin);
	AddBox(Batch, Placement * Origin, LevelTileEnvelope::Get(TileRole, Geometry), bError ? FLinearColor::Red : FLinearColor::Green);
	Lines->Flush();
	Lines->DrawLines(Batch);
}

AActor* ALevelTilePreview::GetPrefabActor() const
{
	return Prefab->GetChildActor();
}

void ALevelTilePreview::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}
