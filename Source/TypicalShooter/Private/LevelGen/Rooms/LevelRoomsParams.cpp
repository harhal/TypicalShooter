#include "LevelGen/Rooms/LevelRoomsParams.h"

float FLevelCoreChances::Get(const ELevelRoomKind Kind) const
{
	switch (Kind)
	{
	case ELevelRoomKind::BigArena: return BigArena;
	case ELevelRoomKind::SmallArena: return SmallArena;
	case ELevelRoomKind::Shop: return Shop;
	case ELevelRoomKind::RewardRoom: return RewardRoom;
	default: return 0.f;
	}
}

float FLevelStructureChances::GetChance(const ELevelRoomKind Kind) const
{
	const bool bArena = Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena;
	return bArena ? Arena : Kind == ELevelRoomKind::Corridor ? Corridor : 0.f;
}

int32 FLevelStructureChances::GetMax(const ELevelRoomKind Kind) const
{
	const bool bArena = Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena;
	return bArena ? MaxPerArena : Kind == ELevelRoomKind::Corridor ? MaxPerCorridor : 0;
}

FLevelCoreChances FLevelCoreChances::All(const float Chance)
{
	FLevelCoreChances Chances;
	Chances.BigArena = Chances.SmallArena = Chances.Shop = Chances.RewardRoom = Chance;
	return Chances;
}
