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

		/** An attack is a state of its own: entered when it may attack, kept without the token, left when it is over, broken by a stagger. */
		bool TestAttackState(FAutomationTestBase& Test, const TCHAR* State, const FGameplayTag Tag, const float Distance)
		{
			const UEnemyAbility* Attack = Enemy->GetAbilities()->Find(Tag);
			if (!Test.TestNotNull(TEXT("It has the ability"), Attack) || !Test.TestNotNull(TEXT("An AI controller"), Controller))
			{
				return false;
			}
			Test.TestTrue(FString::Printf(TEXT("Nobody to fight: its position (%s)"), *States()), Reaches(TEXT("Position"), 0.5f));
			SpawnPlayer(Distance);
			Test.TestTrue(FString::Printf(TEXT("Attacks (%s)"), *States()), Reaches(State, 3.f) && Attack->IsActive());
			Controller->ReleaseAttackToken();
			F.Tick(0.1f);
			Test.TestTrue(TEXT("Goes on whatever the token"), InState(State) && Attack->IsActive());
			Test.TestTrue(FString::Printf(TEXT("Back to its position (%s)"), *States()), Reaches(TEXT("Position"), 5.f) && !Attack->IsActive());
			Test.TestTrue(TEXT("Again after the pause"), Reaches(State, Attack->Cooldown + 3.f));
			Stagger();
			Test.TestTrue(FString::Printf(TEXT("Staggered (%s)"), *States()), Reaches(TEXT("Staggered"), 0.2f) && !Attack->IsActive());
			Test.TestTrue(TEXT("Then its position again"), Reaches(TEXT("Position"), 3.f));
			return true;
		}

		FString States() const
		{
			return FString::JoinBy(Controller->GetActiveStateNames(), TEXT("/"), [](const FName Name) { return Name.ToString(); });
		}
	};
}

#endif
