// What is left of robots (DeathEffects R6-R10): a pile of scrap on the floor, at most a full one; its size tells how much. The server
// decides how much there is, every machine shows it. It lies until somebody takes it.

#pragma once

#include "GameFramework/Actor.h"
#include "Scrap/ScrapPiecesComponent.h"
#include "ScrapPile.generated.h"

/** Arrives as a whole: the new amount and where it came from. */
USTRUCT()
struct FScrapHeld
{
	GENERATED_BODY()

	/** 0-1, 1 is full. */
	UPROPERTY()
	float Amount = 0.f;

	UPROPERTY()
	FScrapSource LastSource;
};

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API AScrapPile : public AActor
{
	GENERATED_BODY()

public:
	AScrapPile();

	/** 0-1, 1 is full. */
	UFUNCTION(BlueprintPure, Category = "Scrap")
	float GetAmount() const { return Held.Amount; }

	UScrapPiecesComponent* GetPieces() const { return Pieces; }

	/** Server: Amount more, which fell apart at Source. */
	void Add(float Amount, const FScrapSource& Source);

	/** Server: takes up to Wanted out, returns how much there was. The empty pile is gone. */
	float Take(float Wanted);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	void SetHeld(float Amount, const FScrapSource& Source);

	UFUNCTION()
	void OnRep_Held();

	UPROPERTY(ReplicatedUsing = OnRep_Held)
	FScrapHeld Held;

	UPROPERTY(VisibleAnywhere, Category = "Scrap")
	TObjectPtr<UScrapPiecesComponent> Pieces;
};
