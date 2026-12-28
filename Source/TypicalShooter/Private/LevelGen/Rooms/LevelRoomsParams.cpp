#include "LevelGen/Rooms/LevelRoomsParams.h"

float FLevelCoreChances::Get(const ELevelRoomKind Kind) const
{
	switch (Kind)
	{
	case ELevelRoomKind::BigArena:
	case ELevelRoomKind::BossArena:
		return BigArena;
	case ELevelRoomKind::SmallArena: return SmallArena;
	case ELevelRoomKind::Shop: return 1.f;
	case ELevelRoomKind::RewardRoom: return RewardRoom;
	default: return 0.f;
	}
}

float FLevelStructureChances::GetChance(const ELevelRoomKind Kind) const
{
	const bool bArena = Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena || Kind == ELevelRoomKind::BossArena;
	return bArena ? Arena : Kind == ELevelRoomKind::Corridor ? Corridor : 0.f;
}

int32 FLevelStructureChances::GetMax(const ELevelRoomKind Kind) const
{
	const bool bArena = Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena || Kind == ELevelRoomKind::BossArena;
	return bArena ? MaxPerArena : Kind == ELevelRoomKind::Corridor ? MaxPerCorridor : 0;
}

FLevelCoreChances FLevelCoreChances::All(const float Chance)
{
	FLevelCoreChances Chances;
	Chances.BigArena = Chances.SmallArena = Chances.RewardRoom = Chance;
	return Chances;
}
