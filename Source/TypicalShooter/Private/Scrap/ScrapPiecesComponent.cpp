#include "Scrap/ScrapPiecesComponent.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Scrap/ScrapPileShape.h"
#include "ServerClock.h"

namespace ScrapPiecesPrivate
{
	/** For Count pieces of the pile from First on: which piece of the source heap each of them is, the same kind if there is one. */
	TArray<int32> MatchSource(const TArray<FScrapPiece>& Pieces, const int32 First, const int32 Count, const int32 SourceFirst)
	{
		TArray<int32> Free;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Free.Add((SourceFirst + Index) % Pieces.Num());
		}
		TArray<int32> Matched;
		for (int32 Index = First; Index < First + Count; ++Index)
		{
			const int32 Same = Free.IndexOfByPredicate([&](const int32 Piece) { return Pieces[Piece].Mesh == Pieces[Index].Mesh; });
			const int32 Taken = FMath::Max(Same, 0);
			Matched.Add(Free[Taken]);
			Free.RemoveAt(Taken);
		}
		return Matched;
	}

	FTransform Between(const FTransform& Start, const FTransform& End, const double Alpha, const double HopHeight)
	{
		FTransform Place;
		Place.Blend(Start, End, FMath::SmoothStep(0.0, 1.0, Alpha));
		Place.AddToTranslation(HopHeight * FMath::Sin(UE_DOUBLE_PI * Alpha) * FVector::UpVector);
		return Place;
	}
}

UScrapPiecesComponent::UScrapPiecesComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UScrapPiecesComponent::Show(const float Amount, const FScrapSource& Source)
{
	const int32 Wanted = Shape ? Shape->CountPieces(Amount) : 0;
	RemovePieces(Shown.Num() - Wanted);
	AddPieces(Wanted - Shown.Num(), Source);
	SetComponentTickEnabled(Move(ServerClock::Now(GetWorld())));
}

void UScrapPiecesComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	SetComponentTickEnabled(Move(ServerClock::Now(GetWorld())));
}

UInstancedStaticMeshComponent& UScrapPiecesComponent::FindKind(UStaticMesh& Mesh)
{
	for (UInstancedStaticMeshComponent* Kind : Kinds)
	{
		if (Kind->GetStaticMesh() == &Mesh)
		{
			return *Kind;
		}
	}
	UInstancedStaticMeshComponent* Kind = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	// Nobody trips over it, shots pass through it.
	Kind->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Kind->SetCanEverAffectNavigation(false); // before the mesh, which would put it into the navmesh
	Kind->SetStaticMesh(&Mesh);
	Kind->SetupAttachment(this);
	Kind->RegisterComponent();
	Kinds.Add(Kind);
	return *Kind;
}

void UScrapPiecesComponent::AddPieces(const int32 Count, const FScrapSource& Source)
{
	if (Count <= 0)
	{
		return;
	}
	const TArray<FScrapPiece>& Pieces = Shape->Pieces;
	const FTransform Heap = FTransform(Source.Rotation, Source.Location).GetRelativeTransform(GetComponentTransform());
	const int32 First = Shown.Num();
	const TArray<int32> Matched = ScrapPiecesPrivate::MatchSource(Pieces, First, Count, Shape->CountPieces(Source.Skipped));
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FScrapPiece& Piece = Pieces[First + Index];
		FShown New;
		New.Kind = &FindKind(*Piece.Mesh);
		New.Start = Pieces[Matched[Index]].Lies * Heap;
		// The last ones lie on top of the others: they go first.
		New.StartTime = Source.Time + SlideSpread * (1.0 - double(Matched[Index]) / Pieces.Num());
		New.bMoving = !New.Start.Equals(Piece.Lies, UE_KINDA_SMALL_NUMBER);
		New.Instance = New.Kind->AddInstance(New.bMoving ? New.Start : Piece.Lies);
		Shown.Add(New);
	}
}

void UScrapPiecesComponent::RemovePieces(const int32 Count)
{
	for (int32 Left = Count; Left > 0; --Left)
	{
		// The last piece of the pile is the last one of its kind, too.
		const FShown Last = Shown.Pop();
		Last.Kind->RemoveInstance(Last.Instance);
	}
}

bool UScrapPiecesComponent::Move(const double Now)
{
	bool bSomeMove = false;
	for (int32 Index = 0; Index < Shown.Num(); ++Index)
	{
		FShown& Piece = Shown[Index];
		if (Piece.bMoving)
		{
			const double Alpha = SlideTime > 0.f ? FMath::Clamp((Now - Piece.StartTime) / SlideTime, 0.0, 1.0) : 1.0;
			const FTransform& Lies = Shape->Pieces[Index].Lies;
			Piece.bMoving = Alpha < 1.0;
			Piece.Kind->UpdateInstanceTransform(Piece.Instance, Piece.bMoving ? ScrapPiecesPrivate::Between(Piece.Start, Lies, Alpha, HopHeight) : Lies, false, true);
			bSomeMove |= Piece.bMoving;
		}
	}
	return bSomeMove;
}
