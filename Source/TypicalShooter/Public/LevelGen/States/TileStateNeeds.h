// Which states a place of the level asks of the tile or slot object standing there (TileStates R13). Bits of ETileState. Pure.

#pragma once

#include "CoreMinimal.h"

enum class ELevelDoorState : uint8;
enum class ELevelSlotKind : uint8;
enum class ELevelTileRole : uint8;

namespace TileStateNeeds
{
	/** bFight: a fight in a room it leads to seals it (R22), whatever its state. */
	TYPICALSHOOTER_API int32 ForDoor(ELevelDoorState State, bool bFight);
	/** bBonus: its boss powers it (R18). */
	TYPICALSHOOTER_API int32 ForExit(bool bBonus);
	TYPICALSHOOTER_API int32 ForShopOffer();
	TYPICALSHOOTER_API int32 ForSlotObject(ELevelSlotKind Kind);

	/** Every need the places of Role may have in a room with puzzles and fights: each must be met by some tile of its set. */
	TYPICALSHOOTER_API TArray<int32> GetAll(ELevelTileRole Role);

	/** "Sealed, AwaitingPower". */
	TYPICALSHOOTER_API FString Describe(int32 States);

	/** Prefab supports all of States; every prefab does if they are 0. */
	TYPICALSHOOTER_API bool IsMetBy(int32 States, const TSoftClassPtr<AActor>& Prefab);
}
