// What a biome builds a layered level from (LevelRooms R9, R14, R20, R21): pieces, door / mechanism classes, arena waves,
// the boss. Part of ULevelBiome.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelRoomsBiome.generated.h"

class AEnemyCharacter;
class ALevelDoor;
class ALevelMechanism;

/** Floor of the cells of one room kind (themed arenas, elevators). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomFloor
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	ELevelRoomKind Kind = ELevelRoomKind::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Prefab;
};

/** Waves of one arena fight. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelArenaWaves
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FEnemyWave> Waves;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelRoomsBiome
{
	GENERATED_BODY()

	/** A cell's floor, origin = the cell's floor centre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Floor;

	/** Floors replacing Floor in rooms of a kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelRoomFloor> KindFloors;

	/** Stairs: origin = the lower cell's floor centre, rising one layer towards +X. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Ramp;

	/** A face: origin = the middle of the face on the floor, +X out of the cell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Wall;

	/** A wall with an opening for a door, placed like Wall. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AActor> Doorway;

	/** None = ALevelDoor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<ALevelDoor> DoorClass;

	/** None = ALevelMechanism. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<ALevelMechanism> MechanismClass;

	/** Each arena plays one of these, picked by the level seed (R9). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TArray<FLevelArenaWaves> ArenaWavePool;

	/** Comes out of a bonus elevator (R14). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rooms")
	TSoftClassPtr<AEnemyCharacter> BossClass;

	const TSoftClassPtr<AActor>& GetFloor(const ELevelRoomKind Kind) const
	{
		const FLevelRoomFloor* Found = KindFloors.FindByPredicate([Kind](const FLevelRoomFloor& Item) { return Item.Kind == Kind; });
		return Found && !Found->Prefab.IsNull() ? Found->Prefab : Floor;
	}
};
