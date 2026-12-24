#include "LevelTileEditor/LevelTileBlueprintPreview.h"

#include "BlueprintEditor.h"
#include "Components/LineBatchComponent.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/World.h"
#include "Hex/HexFaces.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelTileMeasure.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "PreviewScene.h"
#include "UObject/UObjectGlobals.h"

TSharedRef<FLevelTileBlueprintPreview> FLevelTileBlueprintPreview::Create(const TSharedRef<FBlueprintEditor>& Editor)
{
	const TSharedRef<FLevelTileBlueprintPreview> Preview = MakeShareable(new FLevelTileBlueprintPreview(Editor));
	ALevelTileActor::OnConstructed().AddSP(Preview, &FLevelTileBlueprintPreview::HandleTileConstructed);
	FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(Preview, &FLevelTileBlueprintPreview::HandleObjectPropertyChanged);
	Preview->MarkStale();
	return Preview;
}

FLevelTileBlueprintPreview::FLevelTileBlueprintPreview(const TSharedRef<FBlueprintEditor>& InEditor)
	: Editor(InEditor)
	, Blueprint(InEditor->GetBlueprintObj())
{
	ULineBatchComponent* Component = NewObject<ULineBatchComponent>(GetTransientPackage(), NAME_None, RF_Transient);
	InEditor->GetPreviewScene()->AddComponent(Component, FTransform::Identity);
	Lines = Component;
}

FLevelTileBlueprintPreview::~FLevelTileBlueprintPreview()
{
	FTSTicker::RemoveTicker(Pending);
}

ALevelTileActor* FLevelTileBlueprintPreview::GetTile() const
{
	const UClass* Class = Blueprint.IsValid() ? Blueprint->GeneratedClass.Get() : nullptr;
	return Class ? Cast<ALevelTileActor>(Class->GetDefaultObject()) : nullptr;
}

void FLevelTileBlueprintPreview::SetView(const FLevelTilePreviewView& InView)
{
	View = InView;
	View.Layers = FMath::Clamp(View.Layers, 1, ULevelTileEditorSettings::Get().MaxLayers);
	View.CoreRotation = HexFaces::Wrap(View.CoreRotation);
	Refresh();
}

void FLevelTileBlueprintPreview::Refresh()
{
	FTSTicker::RemoveTicker(Pending);
	Pending.Reset();
	const TSharedPtr<FBlueprintEditor> Window = Editor.Pin();
	const ALevelTileActor* Tile = GetTile();
	if (!Window || !Tile || !Lines.IsValid())
	{
		return;
	}
	// The preview actor stands at the origin: the cell lies around it as it would in a level.
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const FTransform CellFrame = LevelTilePreviewLines::GetPlacement(Tile, View, Geometry).Inverse();
	AActor* Shown = Window->GetPreviewActor();
	const FLevelTileMeasure Measure = Shown ? LevelTileMeasure::MeasureActor(*Shown, Shown->GetActorTransform()) : FLevelTileMeasure();
	Issues = LevelTileValidation::Check(*Tile, Shown ? &Measure : nullptr, Geometry);
	const bool bError = Issues.ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; });
	LevelTilePreviewLines::Draw(Tile, View, Geometry, CellFrame, bError, *Lines);
	RebuildParts(Geometry, CellFrame);
	Refreshed.Broadcast();
	GEditor->RedrawAllViewports(false);
}

void FLevelTileBlueprintPreview::RebuildParts(const FLevelRoomGeometry& Geometry, const FTransform& CellFrame)
{
	for (const TWeakObjectPtr<AActor>& Part : Parts)
	{
		if (Part.IsValid())
		{
			Part->Destroy();
		}
	}
	Parts.Reset();
	const ALevelStructureTileActor* Structure = Cast<ALevelStructureTileActor>(GetTile());
	UWorld* World = Lines->GetWorld();
	if (!Structure || !World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FLevelStructurePartPlacement& Placement : Structure->PlaceParts(FLevelCell(0, 0, 0), View.CoreRotation))
	{
		if (UClass* Class = Placement.Prefab.LoadSynchronous())
		{
			Parts.Add(World->SpawnActor<AActor>(Class, ALevelStructureTileActor::GetPartTransform(Placement, Geometry) * CellFrame, Params));
		}
	}
}

TArray<AActor*> FLevelTileBlueprintPreview::GetPartActors() const
{
	TArray<AActor*> Actors;
	for (const TWeakObjectPtr<AActor>& Part : Parts)
	{
		Actors.Add(Part.Get());
	}
	return Actors;
}

void FLevelTileBlueprintPreview::MarkStale()
{
	// A tick later: a compile and a drag in the viewport change the actor many times, and it may be half made now.
	if (!Pending.IsValid())
	{
		Pending = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSPLambda(this, [this](float)
		{
			Refresh();
			return false;
		}));
	}
}

void FLevelTileBlueprintPreview::HandleTileConstructed(const ALevelTileActor& Actor)
{
	if (Lines.IsValid() && Actor.GetWorld() == Lines->GetWorld() && Blueprint.IsValid() && Actor.GetClass() == Blueprint->GeneratedClass)
	{
		MarkStale();
	}
}

void FLevelTileBlueprintPreview::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (Object && Object == GetTile())
	{
		MarkStale();
	}
}
