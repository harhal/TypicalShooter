// The looks of a pile of scrap (DeathEffects R6, R7): as many pieces of its shape as there is scrap. New pieces start where they fell
// out of the robot and slide into the pile one after another; every machine works that out by itself from the server's clock.

#pragma once

#include "Components/SceneComponent.h"
#include "ScrapPiecesComponent.generated.h"

class UInstancedStaticMeshComponent;
class UScrapPileShape;
class UStaticMesh;

/** Where the last scrap of a pile came from: a heap of the same shape that lay there. */
USTRUCT()
struct TYPICALSHOOTER_API FScrapSource
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize10 Location = FVector::ZeroVector;

	UPROPERTY()
	FRotator Rotation = FRotator::ZeroRotator;

	/** This much of that heap, from its first piece on, went to other piles. */
	UPROPERTY()
	float Skipped = 0.f;

	/** Server time, s. */
	UPROPERTY()
	double Time = 0.0;
};

UCLASS(ClassGroup = (Scrap))
class TYPICALSHOOTER_API UScrapPiecesComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UScrapPiecesComponent();

	UPROPERTY(EditDefaultsOnly, Category = "Scrap")
	TObjectPtr<UScrapPileShape> Shape;

	/** One piece gets into the pile in this time. */
	UPROPERTY(EditDefaultsOnly, Category = "Scrap", meta = (ClampMin = "0", Units = "s"))
	float SlideTime = 0.f;

	/** The last piece starts this much later than the first. */
	UPROPERTY(EditDefaultsOnly, Category = "Scrap", meta = (ClampMin = "0", Units = "s"))
	float SlideSpread = 0.f;

	/** How high a piece hops on its way. */
	UPROPERTY(EditDefaultsOnly, Category = "Scrap", meta = (ClampMin = "0", Units = "cm"))
	float HopHeight = 0.f;

	/** The pile holds Amount (0-1) now; what is new in it came from Source. */
	void Show(float Amount, const FScrapSource& Source);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	struct FShown
	{
		UInstancedStaticMeshComponent* Kind = nullptr;
		/** In its Kind. */
		int32 Instance = INDEX_NONE;
		/** In the pile. */
		FTransform Start;
		double StartTime = 0.0;
		bool bMoving = false;
	};

	UInstancedStaticMeshComponent& FindKind(UStaticMesh& Mesh);
	void AddPieces(int32 Count, const FScrapSource& Source);
	void RemovePieces(int32 Count);
	/** Puts the moving pieces where they are at Now; true: some still move. */
	bool Move(double Now);

	/** One component for every mesh of the shape. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Kinds;

	/** In the order of the shape's pieces. */
	TArray<FShown> Shown;
};
