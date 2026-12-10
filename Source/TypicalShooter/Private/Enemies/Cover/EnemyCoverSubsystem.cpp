#include "Enemies/Cover/EnemyCoverSubsystem.h"

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "EngineUtils.h"
#include "LevelGen/Rooms/LevelCover.h"

const FEnemyCoverSpotSettings& UEnemyCoverSubsystem::GetSpotSettings() const
{
	return GetDefault<UEnemyCoordinationSettings>()->CoverSpots;
}

TArray<FEnemyCoverCandidate> UEnemyCoverSubsystem::GetFreeSpots(const AActor* Requester) const
{
	TArray<FEnemyCoverCandidate> Free;
	for (TActorIterator<ALevelCover> It(GetWorld()); It; ++It)
	{
		const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::FromCover(**It, GetSpotSettings());
		for (int32 Index = 0; Index < Spots.Num(); ++Index)
		{
			const FEnemyCoverSpotHandle Handle{*It, Index};
			if (!IsHeldByOther(Handle, Requester))
			{
				Free.Add({Handle, Spots[Index]});
			}
		}
	}
	return Free;
}

bool UEnemyCoverSubsystem::Reserve(const FEnemyCoverSpotHandle& Handle, const AActor* Holder)
{
	if (!Holder || !FindSpot(Handle).IsSet() || IsHeldByOther(Handle, Holder))
	{
		return false;
	}
	// Forget holders that are gone (dead enemies).
	for (auto It = Reservations.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	Reservations.Add(Holder, Handle);
	return true;
}

void UEnemyCoverSubsystem::Release(const AActor* Holder)
{
	Reservations.Remove(Holder);
}

TOptional<FEnemyCoverSpotHandle> UEnemyCoverSubsystem::GetReservation(const AActor* Holder) const
{
	const FEnemyCoverSpotHandle* Handle = Reservations.Find(Holder);
	return Handle ? TOptional<FEnemyCoverSpotHandle>(*Handle) : TOptional<FEnemyCoverSpotHandle>();
}

bool UEnemyCoverSubsystem::IsReservationValid(const AActor* Holder) const
{
	const TOptional<FEnemyCoverSpotHandle> Handle = GetReservation(Holder);
	return Handle.IsSet() && FindSpot(*Handle).IsSet();
}

TOptional<FEnemyCoverSpot> UEnemyCoverSubsystem::FindSpot(const FEnemyCoverSpotHandle& Handle) const
{
	const ALevelCover* Cover = Handle.Cover.Get();
	if (!Cover)
	{
		return {};
	}
	const TArray<FEnemyCoverSpot> Spots = EnemyCoverSpots::FromCover(*Cover, GetSpotSettings());
	return Spots.IsValidIndex(Handle.Index) ? TOptional<FEnemyCoverSpot>(Spots[Handle.Index]) : TOptional<FEnemyCoverSpot>();
}

bool UEnemyCoverSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

bool UEnemyCoverSubsystem::IsHeldByOther(const FEnemyCoverSpotHandle& Handle, const AActor* Requester) const
{
	for (const TPair<TWeakObjectPtr<const AActor>, FEnemyCoverSpotHandle>& Pair : Reservations)
	{
		const AActor* Holder = Pair.Key.Get();
		if (Holder && Holder != Requester && Pair.Value == Handle)
		{
			return true;
		}
	}
	return false;
}
