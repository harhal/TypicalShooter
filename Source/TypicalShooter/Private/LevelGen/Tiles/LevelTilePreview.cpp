// A tile on a hex cell for the tile workshop map (LevelTiles R7).

#include "LevelGen/Tiles/LevelTilePreview.h"

#include "Components/ChildActorComponent.h"
#include "Components/LineBatchComponent.h"
#include "Content/ProblemText.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileEnvelope.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTilePreviewCore.h"
#include "LevelGen/Tiles/LevelTilePreviewPiece.h"
#include "LevelGen/Tiles/LevelTilePreviewSettings.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "TypicalShooter.h"

namespace LevelTilePreviewPrivate
{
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

	FString Describe(const FLevelTileIssue& Issue)
	{
		return PROBLEM_TEXT(TEXT("%s: %s"), Issue.Severity == ELevelTileIssueSeverity::Error ? TEXT("Error") : TEXT("Warning"), *Issue.Message);
	}
}

ALevelTilePreview::ALevelTilePreview()
{
	bIsEditorOnlyActor = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Prefab = CreateDefaultSubobject<UChildActorComponent>(TEXT("Prefab"));
	Prefab->SetupAttachment(RootComponent);
	// Floors, ramps and cores are still: a still actor attaches only to a still parent.
	RootComponent->Mobility = EComponentMobility::Static;
	Prefab->Mobility = EComponentMobility::Static;
	Lines = CreateDefaultSubobject<ULineBatchComponent>(TEXT("Lines"));
	Lines->SetupAttachment(RootComponent);
	Lines->SetHiddenInGame(true);
}

void ALevelTilePreview::Validate()
{
	Rebuild();
	for (const FString& Issue : Issues)
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: %s"), TileClass ? *TileClass->GetName() : TEXT("Tile preview"), *Issue);
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("%s: %d issues"), TileClass ? *TileClass->GetName() : TEXT("Tile preview"), Issues.Num());
}

void ALevelTilePreview::NextVariant()
{
	if (!Set)
	{
		return;
	}
	const ALevelTileActor* Tile = GetTile();
	const FLevelTileSetRole* Group = Tile ? Set->FindRole(Tile->TileRole) : nullptr;
	TArray<TSubclassOf<ALevelTileActor>> Variants;
	for (const FLevelTileSetRole& Candidates : Set->Roles)
	{
		for (const FLevelTileSetEntry& Entry : !Tile || &Candidates == Group ? Candidates.Entries : TArray<FLevelTileSetEntry>())
		{
			if (UClass* Variant = Entry.TileClass.LoadSynchronous())
			{
				Variants.Add(Variant);
			}
		}
	}
	if (!Variants.IsEmpty())
	{
		TileClass = Variants[(Variants.IndexOfByKey(TileClass) + 1) % Variants.Num()];
	}
	Rebuild();
}

const ALevelTileActor* ALevelTilePreview::GetTile() const
{
	return TileClass ? GetDefault<ALevelTileActor>(TileClass) : nullptr;
}

void ALevelTilePreview::Rebuild()
{
	using namespace LevelTilePreviewPrivate;
	const ALevelTileActor* Tile = GetTile();
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const ELevelTileRole TileRole = Tile ? Tile->TileRole : ELevelTileRole::Floor;
	const FLevelRoomPiece Piece = LevelTilePreviewPiece::Make(TileRole, RoomKind, LayerCount);
	const ALevelCellsTileActor* Core = Cast<ALevelCellsTileActor>(Tile);
	const FTransform Placement = Core ? LevelTilePreviewCore::GetTransform(Geometry, CoreRotation) : LevelTilePreviewPiece::GetTransform(Geometry, TileRole, Piece);
	CoreCells = Core ? Core->GetPlacedCells(FLevelCell(0, 0, 0), CoreRotation) : TArray<FLevelPlacedTileCell>();

	// Movable only while it moves: a still component stays where it is in a game world.
	Prefab->SetMobility(EComponentMobility::Movable);
	Prefab->SetRelativeTransform(Placement);
	Prefab->SetMobility(EComponentMobility::Static);
	Prefab->SetChildActorClass(TileClass);
	AActor* Shown = GetPrefabActor();
	RebuildParts(Geometry);

	TArray<FLevelTileIssue> Found;
	if (Tile)
	{
		const FLevelTileMeasure Measure = Shown ? LevelTileMeasure::MeasureActor(*Shown, Shown->GetActorTransform()) : FLevelTileMeasure();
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
	const ULevelTilePreviewSettings& Settings = ULevelTilePreviewSettings::Get();
	TArray<FBatchedLine> Batch;
	AddAll(Batch, Origin, Neighbors, Settings.NeighborColor);
	AddAll(Batch, Origin, Cell, Settings.CellColor);
	AddAll(Batch, Origin, Face, Settings.FaceColor);
	AddArrow(Batch, Placement * Origin);
	const FBox Envelope = Tile ? LevelTileEnvelope::GetFor(*Tile, Geometry) : LevelTileEnvelope::Get(TileRole, Geometry);
	AddBox(Batch, Placement * Origin, Envelope, bError ? Settings.ErrorColor : Settings.ValidColor);
	Lines->Flush();
	Lines->DrawLines(Batch);
	LevelTilePreviewCore::DrawCells(Geometry, CoreCells, Origin, *Lines);
}

void ALevelTilePreview::RebuildParts(const FLevelRoomGeometry& Geometry)
{
	for (UChildActorComponent* Part : Parts)
	{
		if (Part)
		{
			Part->DestroyComponent();
		}
	}
	Parts.Reset();
	const ALevelStructureTileActor* Structure = Cast<ALevelStructureTileActor>(GetTile());
	if (!Structure)
	{
		return;
	}
	// Placed with the anchor on cell (0, 0, 0), turned as the builder may turn the structure.
	for (const FLevelStructurePartPlacement& Placement : Structure->PlaceParts(FLevelCell(0, 0, 0), CoreRotation))
	{
		UChildActorComponent* Part = NewObject<UChildActorComponent>(this, NAME_None, RF_Transient);
		Part->SetupAttachment(RootComponent);
		Part->SetRelativeTransform(ALevelStructureTileActor::GetPartTransform(Placement, Geometry));
		Part->RegisterComponent();
		Part->SetChildActorClass(Placement.Prefab.LoadSynchronous());
		Parts.Add(Part);
	}
}

TArray<AActor*> ALevelTilePreview::GetPartActors() const
{
	TArray<AActor*> Actors;
	for (const UChildActorComponent* Part : Parts)
	{
		Actors.Add(Part ? Part->GetChildActor() : nullptr);
	}
	return Actors;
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
