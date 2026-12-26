// An enemy type blueprint run by its own behaviour tree in a bare world, with a player to fight (tests
// TypicalShooter.Enemies.Behavior.<Type>States).

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemyTypeTree
{
	struct FRunning
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		ACharacter* Player = nullptr;

		explicit FRunning(const TCHAR* Type)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			Enemy = SpawnType(Type, FVector(0.f, 0.f, 100.f));
			Controller = Cast<AEnemyAIController>(Enemy->GetController());
		}

		AEnemyCharacter* SpawnType(const TCHAR* Type, const FVector& Location) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AEnemyCharacter* Spawned = F.World->SpawnActor<AEnemyCharacter>(EnemyTypesTestContent::LoadTypeClass(Type), Location, FRotator::ZeroRotator, Params);
			if (!Spawned->GetController())
			{
				Spawned->SpawnDefaultController();
			}
			return Spawned;
		}

		void SpawnPlayer(const float Distance)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = F.World->SpawnActor<ACharacter>(FVector(Distance, 0.f, 100.f), FRotator::ZeroRotator, Params);
			F.World->SpawnActor<APlayerController>()->Possess(Player);
		}

		bool InState(const TCHAR* State) const { return Controller->GetActiveStateNames().Contains(FName(State)); }

		/** Ticks until State is active, at most Seconds; true if it is. */
		bool Reaches(const TCHAR* State, const float Seconds) const
		{
			for (float Time = 0.f; Time < Seconds && !InState(State); Time += 1.f / 60.f)
			{
				F.Tick(1.f / 60.f);
			}
			return InState(State);
		}

		void Stagger() const { EnemiesTest::Hit(Enemy, Enemy->GetHealth()->GetMaxHealth() * 0.4f); }

		FString States() const
		{
			return FString::JoinBy(Controller->GetActiveStateNames(), TEXT("/"), [](const FName Name) { return Name.ToString(); });
		}
	};
}

#endif
