// Leads corridors to a block that already stands (ArenaCores R14): the boss arena is placed first, the last zone has to reach
// its door. Pure.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace LevelRooms
{
	/** How the corridors to a block are laid. */
	struct FLevelCorridorPathRequest
	{
		/** The corridors the way may start from. */
		TArray<int32> From;
		int32 Target = INDEX_NONE;
		int32 Zone = 0;
		/** Cells of one corridor; one with stairs at its end may take a cell more. */
		int32 MaxLength = 1;
		/** The door into Target. */
		ELevelDoorState Door = ELevelDoorState::Arena;
	};

	/**
	 * The shortest way over free cells, with stairs between layers, from one of From to a passable cell of Target; it becomes
	 * corridors with open doorways between them. Blocks that touch already get only the door. False when there is no way (the
	 * layout is then unchanged). Equally short ways are picked by Random.
	 */
	TYPICALSHOOTER_API bool LayCorridorTo(FLevelRoomLayout& Layout, const FLevelCorridorPathRequest& Request, FRandomStream& Random);
}
