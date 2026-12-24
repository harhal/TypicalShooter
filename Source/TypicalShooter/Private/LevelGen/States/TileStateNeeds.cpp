#include "LevelGen/States/TileStateNeeds.h"

#include "Content/ProblemText.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/States/TileStateInfo.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/Tiles/LevelTile.h"

int32 TileStateNeeds::ForDoor(const ELevelDoorState State, const bool bFight)
{
	int32 States = bFight ? TileStates::MakeStates({ETileState::Sealed}) : 0;
	switch (State)
	{
	case ELevelDoorState::Arena: States |= TileStates::MakeStates({ETileState::Sealed}); break;
	case ELevelDoorState::Broken: States |= TileStates::MakeStates({ETileState::Broken}); break;
	case ELevelDoorState::Mechanism:
	case ELevelDoorState::RewardRoomWall: States |= TileStates::MakeStates({ETileState::AwaitingPower}); break;
	case ELevelDoorState::Elevator: States |= TileStates::MakeStates({ETileState::Sealed, ETileState::AwaitingPower}); break;
	default: break;
	}
	return States;
}

int32 TileStateNeeds::ForExit(const bool bBonus)
{
	return bBonus ? TileStates::MakeStates({ETileState::Sealed, ETileState::AwaitingPower}) : TileStates::MakeStates({ETileState::Sealed});
}

int32 TileStateNeeds::ForShopOffer()
{
	return TileStates::MakeStates({ETileState::AwaitingPower});
}

int32 TileStateNeeds::ForSlotObject(const ELevelSlotKind)
{
	// Triggers await the won fight, a mechanism may await its own power; a fight seals all of them.
	return TileStates::MakeStates({ETileState::Sealed, ETileState::AwaitingPower});
}

TArray<int32> TileStateNeeds::GetAll(const ELevelTileRole Role)
{
	switch (Role)
	{
	case ELevelTileRole::Door:
		return {ForDoor(ELevelDoorState::Arena, true), ForDoor(ELevelDoorState::Mechanism, false), ForDoor(ELevelDoorState::Mechanism, true),
			ForDoor(ELevelDoorState::Broken, false)};
	case ELevelTileRole::Exit: return {ForExit(false), ForExit(true)};
	case ELevelTileRole::ShopOffer: return {ForShopOffer()};
	default: return {};
	}
}

FString TileStateNeeds::Describe(const int32 States)
{
	TArray<FString> Names;
	for (const ETileState State : {ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower})
	{
		if (TileStates::Supports(States, State))
		{
			Names.Add(StaticEnum<ETileState>()->GetNameStringByValue(static_cast<int64>(State)));
		}
	}
	return FString::Join(Names, *PROBLEM_TEXT(TEXT(", ")));
}

bool TileStateNeeds::IsMetBy(const int32 States, const TSoftClassPtr<AActor>& Prefab)
{
	if (States == 0)
	{
		return true;
	}
	const FTileStateInfo Info = TileStates::Describe(Prefab.LoadSynchronous());
	for (const ETileState State : {ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower})
	{
		if (TileStates::Supports(States, State) && !Info.Supports(State))
		{
			return false;
		}
	}
	return Info.bHasState;
}
