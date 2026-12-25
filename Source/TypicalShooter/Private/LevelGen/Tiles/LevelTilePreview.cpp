// A tile on a hex cell for the tile workshop map (LevelTiles R7).

#include "LevelGen/Tiles/LevelTilePreview.h"

#include "Components/ChildActorComponent.h"
#include "Components/LineBatchComponent.h"
#include "Content/ProblemText.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelGen/Tiles/LevelTilePreviewLines.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "TypicalShooter.h"

namespace LevelTilePreviewPrivate
{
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
	const FLevelTilePreviewView View{RoomKind, LayerCount, CoreRotation};
	CoreCells = LevelTilePreviewLines::GetCoreCells(Tile, View);

	// Movable only while it moves: a still component stays where it is in a game world.
	Prefab->SetMobility(EComponentMobility::Movable);
	Prefab->SetRelativeTransform(LevelTilePreviewLines::GetPlacement(Tile, View, Geometry));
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

	LevelTilePreviewLines::Draw(Tile, View, Geometry, GetActorTransform(), bError, *Lines);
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
