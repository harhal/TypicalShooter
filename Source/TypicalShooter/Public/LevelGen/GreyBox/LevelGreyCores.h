// Grey box room cores (LevelGenerationRules B1, catalogue of stage B): a shop counter, a reward room safe / pedestal, a
// conference hall and a ritual hall for big arenas, an accounting office for small ones. A few boxes each, with the points
// and trigger slots their tile needs; the catalogue lists the footprint, room kinds and style of each.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/GreyBox/LevelGreyBox.h"
#include "LevelGen/Rooms/LevelCell.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/Tiles/LevelTileCell.h"
#include "LevelGreyCores.generated.h"

enum class ELevelRoomKind : uint8;
class ULevelRewardPointComponent;
class ULevelSpawnPointComponent;
class ULevelSlotComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API ALevelGreyCore : public ALevelGreyBox
{
	GENERATED_BODY()

public:
	ALevelGreyCore();

	/** Centre of footprint cell (Q, R) on its floor, relative to the anchor (default level geometry). */
	static FVector GetCellOffset(int32 Q, int32 R);

protected:
	void AddRewardPoint(FName Name, const FVector& Location);
	/** An arena's reward point with the slot of its puzzle's lamps over it (BiomeSettings R19). */
	void AddArenaReward(FName Name, const FVector& Location);
	void AddSpawnPoint(FName Name, const FVector& Location);
	/** A slot at Location facing Yaw (the trigger's front), taking Kinds. */
	void AddSlot(FName Name, const FVector& Location, double Yaw, const TArray<ELevelSlotKind>& Kinds);
	/** A box from A to B on the floor (centres), Width wide, Height high. */
	void AddBeam(const FVector& A, const FVector& B, double Width, double Height);
};

/** Shop: a counter at the back of the cell, three offers on it. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyCoreCounter : public ALevelGreyCore
{
	GENERATED_BODY()
public:
	ALevelGreyCoreCounter();
protected:
	virtual void BuildGeometry() override;
};

/** Reward room: a safe, the reward in front of it. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyCoreSafe : public ALevelGreyCore
{
	GENERATED_BODY()
public:
	ALevelGreyCoreSafe();
protected:
	virtual void BuildGeometry() override;
};

/** Reward room: a pedestal in the middle, the reward on top. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyCorePedestal : public ALevelGreyCore
{
	GENERATED_BODY()
public:
	ALevelGreyCorePedestal();
protected:
	virtual void BuildGeometry() override;
};

/** Big arena, three cells in a row: a long table, rewards at its ends, trigger slots on its sides. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyCoreConference : public ALevelGreyCore
{
	GENERATED_BODY()
public:
	ALevelGreyCoreConference();
protected:
	virtual void BuildGeometry() override;
};

/** Big arena, three cells round a corner: an altar with the reward, three obelisks with slots, portals in the cells. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyCoreRitual : public ALevelGreyCore
{
	GENERATED_BODY()
public:
	ALevelGreyCoreRitual();
protected:
	virtual void BuildGeometry() override;
};

/** Small arena, two cells: a desk in each, buttons on them, the reward behind the first. */
UCLASS()
class TYPICALSHOOTER_API ALevelGreyCoreAccounting : public ALevelGreyCore
{
	GENERATED_BODY()
public:
	ALevelGreyCoreAccounting();
protected:
	virtual void BuildGeometry() override;
};

/** A grey core of the catalogue: what its tile needs. */
struct FLevelGreyCoreEntry
{
	const TCHAR* Name = nullptr;
	UClass* Class = nullptr;
	TArray<FHhAxialCoord> Footprint;
	TArray<ELevelRoomKind> Kinds;
	bool bAllowsDoorCells = false;
	/** Asset name of the arena style built around it (for when styles name their cores, BiomeSettings R7); none = any. */
	const TCHAR* Style = nullptr;
	/** The role of each Footprint cell (CoreEditor R1); missing = Solid. */
	TArray<ELevelTileCellRole> Roles;

	/** Footprint with Roles, as the core tile's cells. */
	TArray<FLevelTileCell> GetCells() const;
};

namespace LevelGreyCores
{
	TYPICALSHOOTER_API TArray<FLevelGreyCoreEntry> GetCatalogue();
}
