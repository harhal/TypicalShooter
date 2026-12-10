// Registry of arena cover for enemies (enemy tactics R7): the standing ALevelCovers' spots (EnemyCoverSpots), one enemy
// per spot. Spots are rebuilt from the covers on every query (few covers, deterministic order), so a broken / destroyed
// cover drops its spots and its holders' reservations stop being valid at once.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Cover/EnemyCoverSpots.h"
#include "Subsystems/WorldSubsystem.h"
#include "EnemyCoverSubsystem.generated.h"

/** A spot: its cover and its index in EnemyCoverSpots::FromCover. */
struct FEnemyCoverSpotHandle
{
	TWeakObjectPtr<ALevelCover> Cover;
	int32 Index = INDEX_NONE;

	bool operator==(const FEnemyCoverSpotHandle& Other) const { return Cover == Other.Cover && Index == Other.Index; }
};

struct FEnemyCoverCandidate
{
	FEnemyCoverSpotHandle Handle;
	FEnemyCoverSpot Spot;
};

UCLASS()
class TYPICALSHOOTER_API UEnemyCoverSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	const FEnemyCoverSpotSettings& GetSpotSettings() const;

	/** Spots of standing covers nobody else holds (Requester's own one included). */
	TArray<FEnemyCoverCandidate> GetFreeSpots(const AActor* Requester) const;

	/** Takes Handle for Holder, giving back its previous spot; false if the spot is gone or held by another. */
	bool Reserve(const FEnemyCoverSpotHandle& Handle, const AActor* Holder);
	void Release(const AActor* Holder);

	TOptional<FEnemyCoverSpotHandle> GetReservation(const AActor* Holder) const;

	/** Holder has a spot and its cover still stands. */
	bool IsReservationValid(const AActor* Holder) const;

	/** The spot, if its cover still stands. */
	TOptional<FEnemyCoverSpot> FindSpot(const FEnemyCoverSpotHandle& Handle) const;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	/** Holder of Handle other than Requester, with stale holders (destroyed) skipped. */
	bool IsHeldByOther(const FEnemyCoverSpotHandle& Handle, const AActor* Requester) const;

	TMap<TWeakObjectPtr<const AActor>, FEnemyCoverSpotHandle> Reservations;
};
