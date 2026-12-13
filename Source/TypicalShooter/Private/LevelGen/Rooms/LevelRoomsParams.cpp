#include "LevelGen/Rooms/LevelRoomsParams.h"

float FLevelCoreChances::Get(const ELevelRoomKind Kind) const
{
	switch (Kind)
	{
	case ELevelRoomKind::BigArena: return BigArena;
	case ELevelRoomKind::SmallArena: return SmallArena;
	case ELevelRoomKind::Normal: return Normal;
	case ELevelRoomKind::Shop: return Shop;
	case ELevelRoomKind::Secret: return RewardRoom;
	default: return 0.f;
	}
}

FLevelCoreChances FLevelCoreChances::All(const float Chance)
{
	FLevelCoreChances Chances;
	Chances.BigArena = Chances.SmallArena = Chances.Normal = Chances.Shop = Chances.RewardRoom = Chance;
	return Chances;
}
