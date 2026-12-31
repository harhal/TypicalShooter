// Shared by the tests of the leech: a world with a floor, the leech at the origin, and a player with blood.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Blood/BloodTankComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Tests/BloodTestFixture.h"
#include "Tests/TestLeech.h"

namespace LeechTest
{
	struct FScene
	{
		const BloodTest::FRulesScope Scope;
		const ShootingTest::FWorldFixture F{true};
		AEnemyLeech* Leech = nullptr;
		ACharacter* Player = nullptr;
		UHealthComponent* PlayerHealth = nullptr;

		explicit FScene(UClass* LeechClass = ATestEnemyLeech::StaticClass())
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			Leech = Spawn<AEnemyLeech>(LeechClass, FVector::ZeroVector);
			if (Leech && !Leech->GetController())
			{
				Leech->SpawnDefaultController();
			}
		}

		template <class T>
		T* Spawn(UClass* Class, const FVector& Floor) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return F.World->SpawnActor<T>(Class, Floor + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
		}

		void SpawnPlayer(const FVector& Floor)
		{
			Player = Spawn<ACharacter>(ACharacter::StaticClass(), Floor);
			F.World->SpawnActor<APlayerController>()->Possess(Player);
			UAbilitySystemComponent* Asc = NewObject<UAbilitySystemComponent>(Player);
			Asc->RegisterComponent();
			PlayerHealth = BloodTest::GiveBlood(*Player, *Asc);
		}

		/** The player's shot at the leech. */
		void Shoot(const float Amount) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			Damage.Instigator = Player;
			IShotDamageReceiver::FindOnActor(Leech)->ReceiveShotDamage(Damage, FHitResult());
		}

		/** Uses the ability on whom the leech is after, as its tree would. */
		bool Use(const FGameplayTag Tag) const { return Leech->GetAbilities()->Use(Tag, Leech->ChooseTarget()); }

		/** Ticks until Condition holds, at most Seconds; true if it does. */
		bool Until(const TFunctionRef<bool()> Condition, const float Seconds) const
		{
			for (float Time = 0.f; Time < Seconds && !Condition(); Time += 1.f / 60.f)
			{
				F.Tick(1.f / 60.f);
			}
			return Condition();
		}

		bool InState(const TCHAR* State) const
		{
			const AEnemyAIController* Controller = Cast<AEnemyAIController>(Leech->GetController());
			return Controller && Controller->GetActiveStateNames().Contains(FName(State));
		}

		UBloodPuddleSubsystem& Blood() const { return *F.World->GetSubsystem<UBloodPuddleSubsystem>(); }

		float OnFloor() const
		{
			float Sum = 0.f;
			for (const ABloodPuddle* Puddle : Blood().GetPuddles())
			{
				Sum += Puddle->GetPortions();
			}
			return Sum;
		}

		float InTank() const { return Leech->GetTank()->GetPortions(); }
	};
}

#endif
