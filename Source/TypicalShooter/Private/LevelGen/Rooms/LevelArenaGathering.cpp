// A fight of an arena waiting for every player to be inside (LevelRooms R9a).

#include "LevelGen/Rooms/LevelArena.h"

#include "EngineUtils.h"
#include "TypicalShooter.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/SpectatorPawn.h"
#include "LevelGen/Rooms/LevelDoor.h"

bool ALevelArena::StartFightWithAll(const TArray<FEnemyWave>& InWaves, const FVector* SpawnAt)
{
	if (!CanStartFight())
	{
		return false;
	}
	State = ELevelArenaState::Gathering;
	WaitingWaves = InWaves;
	WaitingSpawnAt = SpawnAt ? TOptional<FVector>(*SpawnAt) : TOptional<FVector>();
	UpdateGathering();
	return true;
}

void ALevelArena::UpdateGathering()
{
	const TArray<const APawn*> Players = GetPlayers();
	if (AreAllInside(Players))
	{
		const TArray<FEnemyWave> Next = MoveTemp(WaitingWaves);
		BeginFight(Next, WaitingSpawnAt.GetPtrOrNull());
		return;
	}
	for (ALevelDoor* Door : Doors)
	{
		if (IsValid(Door))
		{
			Door->SetArenaLocked(!IsAnyoneBehind(*Door, Players));
		}
	}
}

TArray<const APawn*> ALevelArena::GetPlayers() const
{
	TArray<const APawn*> Players;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		if (!It->IsA<AEnemyCharacter>() && !It->IsA<ASpectatorPawn>())
		{
			Players.Add(*It);
		}
	}
	return Players;
}

bool ALevelArena::IsInside(const APawn& Player) const
{
	return Cells.Contains(Geometry.FindCell(Player.GetActorLocation()));
}

bool ALevelArena::IsPlayerInside() const
{
	return GetPlayers().ContainsByPredicate([this](const APawn* Player) { return IsInside(*Player); });
}

bool ALevelArena::AreAllInside(const TArray<const APawn*>& Players) const
{
	const bool bDoorwayTaken = Doors.ContainsByPredicate([](const ALevelDoor* Door) { return IsValid(Door) && Door->IsDoorwayTaken(); });
	return !bDoorwayTaken && !Players.ContainsByPredicate([this](const APawn* Player)
	{
		return !IsInside(*Player) && !AirCells.Contains(Geometry.FindCell(Player->GetActorLocation()));
	});
}

bool ALevelArena::IsAnyoneBehind(const ALevelDoor& Door, const TArray<const APawn*>& Players) const
{
	const TArray<FLevelCell>* Behind = CellsBehindDoors.Find(&Door);
	return Players.ContainsByPredicate([this, Behind](const APawn* Player)
	{
		return Behind ? Behind->Contains(Geometry.FindCell(Player->GetActorLocation())) : !IsInside(*Player);
	});
}
