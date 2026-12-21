#include "LevelGen/GreyBox/LevelGreyCores.h"

#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"

namespace LevelGreyCoresImpl
{
	const TArray<ELevelSlotKind> ShotKinds = {ELevelSlotKind::Target, ELevelSlotKind::Destructible};
	const TArray<ELevelSlotKind> AllKinds = {ELevelSlotKind::Target, ELevelSlotKind::Destructible, ELevelSlotKind::Button};

	double YawOf(const FVector& Direction)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(Direction.Y, Direction.X));
	}

	/** Unit direction from cell (0, 0) to (1, 0) and the one across it (left). */
	FVector Along() { return ALevelGreyCore::GetCellOffset(1, 0).GetSafeNormal(); }
	FVector Across() { return FVector(-Along().Y, Along().X, 0.0); }

	FVector RitualCentre()
	{
		return (ALevelGreyCore::GetCellOffset(0, 0) + ALevelGreyCore::GetCellOffset(1, 0) + ALevelGreyCore::GetCellOffset(0, 1)) / 3.0;
	}

	const FIntPoint RitualCells[] = {FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1)};

	/** Obelisk I of the ritual hall: in its cell, a third of the way to the altar. */
	FVector ObeliskAt(const int32 Index)
	{
		const FVector Cell = ALevelGreyCore::GetCellOffset(RitualCells[Index].X, RitualCells[Index].Y);
		return FMath::Lerp(Cell, RitualCentre(), 0.35);
	}
}

ALevelGreyCore::ALevelGreyCore()
{
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/Prototyping/Materials/Common/Common/Common/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
}

FVector ALevelGreyCore::GetCellOffset(const int32 Q, const int32 R)
{
	const FLevelRoomGeometry Geometry;
	return Geometry.GetCellLocation(FLevelCell(Q, R, 0)) - Geometry.GetCellLocation(FLevelCell(0, 0, 0));
}

void ALevelGreyCore::AddRewardPoint(const FName Name, const FVector& Location)
{
	ULevelRewardPointComponent* Point = CreateDefaultSubobject<ULevelRewardPointComponent>(Name);
	Point->SetupAttachment(RootComponent);
	Point->SetRelativeLocation(Location);
}

void ALevelGreyCore::AddArenaReward(const FName Name, const FVector& Location)
{
	constexpr double LampHeight = 220.0;
	AddRewardPoint(Name, Location);
	ULevelPowerLampsComponent* Lamps = CreateDefaultSubobject<ULevelPowerLampsComponent>(*(Name.ToString() + TEXT("Lamps")));
	Lamps->SetupAttachment(RootComponent);
	Lamps->SetRelativeLocation(FVector(Location.X, Location.Y, LampHeight));
}

void ALevelGreyCore::AddSpawnPoint(const FName Name, const FVector& Location)
{
	ULevelSpawnPointComponent* Point = CreateDefaultSubobject<ULevelSpawnPointComponent>(Name);
	Point->SetupAttachment(RootComponent);
	Point->SetRelativeLocation(Location);
}

void ALevelGreyCore::AddSlot(const FName Name, const FVector& Location, const double Yaw, const TArray<ELevelSlotKind>& Kinds)
{
	ULevelSlotComponent* Slot = CreateDefaultSubobject<ULevelSlotComponent>(Name);
	Slot->SetupAttachment(RootComponent);
	Slot->SetRelativeLocation(Location);
	Slot->SetRelativeRotation(FRotator(0.0, Yaw, 0.0));
	Slot->Kinds = 0;
	for (const ELevelSlotKind Kind : Kinds)
	{
		Slot->Kinds |= ULevelSlotComponent::MakeKinds({Kind});
	}
}

void ALevelGreyCore::AddBeam(const FVector& A, const FVector& B, const double Width, const double Height)
{
	const FVector Delta = B - A;
	AddBox((A + B) / 2.0 + FVector(0.0, 0.0, Height / 2.0), FVector(Delta.Size2D() / 2.0, Width / 2.0, Height / 2.0),
		FRotator(0.0, LevelGreyCoresImpl::YawOf(Delta), 0.0));
}

ALevelGreyCoreCounter::ALevelGreyCoreCounter()
{
	for (int32 Index = 0; Index < 3; ++Index)
	{
		AddRewardPoint(*FString::Printf(TEXT("Offer%d"), Index), FVector(220.0, (Index - 1) * 140.0, 100.0));
	}
}

void ALevelGreyCoreCounter::BuildGeometry()
{
	AddBox(FVector(220.0, 0.0, 50.0), FVector(50.0, 240.0, 50.0));
}

ALevelGreyCoreSafe::ALevelGreyCoreSafe()
{
	AddRewardPoint(TEXT("Reward"), FVector(-110.0, 0.0, 0.0));
}

void ALevelGreyCoreSafe::BuildGeometry()
{
	AddBox(FVector(40.0, 0.0, 90.0), FVector(50.0, 60.0, 90.0));
}

ALevelGreyCorePedestal::ALevelGreyCorePedestal()
{
	AddRewardPoint(TEXT("Reward"), FVector(0.0, 0.0, 100.0));
}

void ALevelGreyCorePedestal::BuildGeometry()
{
	AddBox(FVector(0.0, 0.0, 50.0), FVector(45.0, 45.0, 50.0));
}

ALevelGreyCoreConference::ALevelGreyCoreConference()
{
	using namespace LevelGreyCoresImpl;
	const FVector End = GetCellOffset(2, 0);
	AddArenaReward(TEXT("RewardNear"), Along() * 120.0 + FVector(0.0, 0.0, 80.0));
	AddArenaReward(TEXT("RewardFar"), End - Along() * 120.0 + FVector(0.0, 0.0, 80.0));
	for (const double Side : {-1.0, 1.0})
	{
		const FVector Out = Across() * Side;
		AddSlot(Side < 0.0 ? TEXT("SlotRight") : TEXT("SlotLeft"), End / 2.0 + Out * 75.0 + FVector(0.0, 0.0, 50.0), YawOf(Out), AllKinds);
		AddSlot(Side < 0.0 ? TEXT("MechanismRight") : TEXT("MechanismLeft"), End / 2.0 + Out * 190.0, YawOf(Out), {ELevelSlotKind::Mechanism});
	}
}

void ALevelGreyCoreConference::BuildGeometry()
{
	AddBeam(FVector::ZeroVector, GetCellOffset(2, 0), 140.0, 80.0);
}

ALevelGreyCoreRitual::ALevelGreyCoreRitual()
{
	using namespace LevelGreyCoresImpl;
	AddArenaReward(TEXT("Reward"), RitualCentre() + FVector(0.0, 0.0, 100.0));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Obelisk = ObeliskAt(Index);
		const FVector Out = (Obelisk - RitualCentre()).GetSafeNormal2D();
		AddSlot(*FString::Printf(TEXT("Slot%d"), Index), Obelisk + Out * 35.0 + FVector(0.0, 0.0, 120.0), YawOf(Out), ShotKinds);
		const FVector Aside(-Out.Y, Out.X, 0.0);
		AddSlot(*FString::Printf(TEXT("Mechanism%d"), Index), Obelisk + Aside * 130.0, YawOf(Aside), {ELevelSlotKind::Mechanism});
		const FVector Cell = GetCellOffset(RitualCells[Index].X, RitualCells[Index].Y);
		AddSpawnPoint(*FString::Printf(TEXT("Portal%d"), Index), Cell + (Cell - RitualCentre()).GetSafeNormal2D() * 120.0);
	}
}

void ALevelGreyCoreRitual::BuildGeometry()
{
	using namespace LevelGreyCoresImpl;
	AddBox(RitualCentre() + FVector(0.0, 0.0, 50.0), FVector(80.0, 80.0, 50.0));
	for (int32 Index = 0; Index < 3; ++Index)
	{
		AddBox(ObeliskAt(Index) + FVector(0.0, 0.0, 120.0), FVector(30.0, 30.0, 120.0));
	}
}

ALevelGreyCoreAccounting::ALevelGreyCoreAccounting()
{
	using namespace LevelGreyCoresImpl;
	AddArenaReward(TEXT("Reward"), -Along() * 200.0);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		AddSlot(*FString::Printf(TEXT("Button%d"), Index), GetCellOffset(Index, 0) - Along() * 45.0 + FVector(0.0, 0.0, 80.0),
			YawOf(-Along()), {ELevelSlotKind::Button, ELevelSlotKind::Target});
		AddSlot(*FString::Printf(TEXT("Mechanism%d"), Index), GetCellOffset(Index, 0) + Along() * 130.0, YawOf(Along()), {ELevelSlotKind::Mechanism});
	}
}

void ALevelGreyCoreAccounting::BuildGeometry()
{
	using namespace LevelGreyCoresImpl;
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const FVector Desk = GetCellOffset(Index, 0);
		AddBeam(Desk - Across() * 160.0, Desk + Across() * 160.0, 80.0, 75.0);
	}
}

TArray<FLevelTileCell> FLevelGreyCoreEntry::GetCells() const
{
	TArray<FLevelTileCell> Cells = LevelTileCells::MakeSolid(Footprint);
	for (int32 Index = 0; Index < Cells.Num() && Index < Roles.Num(); ++Index)
	{
		Cells[Index].Role = Roles[Index];
	}
	return Cells;
}

TArray<FLevelGreyCoreEntry> LevelGreyCores::GetCatalogue()
{
	const FHhAxialCoord Anchor(0, 0);
	return {
		{TEXT("Counter"), ALevelGreyCoreCounter::StaticClass(), {Anchor}, {ELevelRoomKind::Shop}, false, nullptr},
		{TEXT("Safe"), ALevelGreyCoreSafe::StaticClass(), {Anchor}, {ELevelRoomKind::Secret}, true, nullptr},
		{TEXT("Pedestal"), ALevelGreyCorePedestal::StaticClass(), {Anchor}, {ELevelRoomKind::Secret}, true, nullptr},
		{TEXT("Conference"), ALevelGreyCoreConference::StaticClass(), {Anchor, FHhAxialCoord(1, 0), FHhAxialCoord(2, 0)},
			{ELevelRoomKind::BigArena}, false, TEXT("DA_ArenaStyle_Security")},
		// The altar's cell is solid; enemies come out of the portals of the other two (CoreEditor R8).
		{TEXT("Ritual"), ALevelGreyCoreRitual::StaticClass(), {Anchor, FHhAxialCoord(1, 0), FHhAxialCoord(0, 1)},
			{ELevelRoomKind::BigArena}, false, TEXT("DA_ArenaStyle_Ritual"),
			{ELevelTileCellRole::Solid, ELevelTileCellRole::SpawnPoint, ELevelTileCellRole::SpawnPoint}},
		{TEXT("Accounting"), ALevelGreyCoreAccounting::StaticClass(), {Anchor, FHhAxialCoord(1, 0)}, {ELevelRoomKind::SmallArena}, false,
			TEXT("DA_ArenaStyle_Security")},
	};
}
