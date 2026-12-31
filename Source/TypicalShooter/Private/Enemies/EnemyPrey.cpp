#include "Enemies/EnemyPrey.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"

TArray<APawn*> EnemyPrey::FindLiving(const UWorld& World)
{
	TArray<APawn*> Living;
	for (FConstPlayerControllerIterator It = World.GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Pawn = It->IsValid() ? (*It)->GetPawn() : nullptr;
		const UPlayerLifeComponent* Life = UPlayerLifeComponent::Find(Pawn);
		if (IsValid(Pawn) && !(Life && Life->IsDead()))
		{
			Living.Add(Pawn);
		}
	}
	return Living;
}
