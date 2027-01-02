// Shared by the tests of the tie parasite: a world with a floor, the parasite at the origin, office workers and a player.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/OfficeWorkersTestActor.h"
#include "Tests/TestTieParasite.h"

namespace TieParasiteTest
{
	struct FScene
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemyTieParasite* Parasite = nullptr;
		ACharacter* Player = nullptr;
		UHealthComponent* PlayerHealth = nullptr;

		explicit FScene(UClass* ParasiteClass = ATestEnemyTieParasite::StaticClass())
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			Parasite = Spawn<AEnemyTieParasite>(ParasiteClass, FVector(0.0, 0.0, 30.0));
			if (Parasite && !Parasite->GetController())
			{
				Parasite->SpawnDefaultController();
			}
		}

		template <class T>
		T* Spawn(UClass* Class, const FVector& Location) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return F.World->SpawnActor<T>(Class, Location, FRotator::ZeroRotator, Params);
		}

		/** Stands on the floor there. */
		AOfficeWorker* SpawnWorker(const FVector& Floor) const
		{
			const double HalfHeight = GetDefault<AOfficeWorker>(OfficeWorkersTest::LoadWorkerClass())->GetSimpleCollisionHalfHeight();
			return OfficeWorkersTest::Spawn(*F.World, Floor + FVector(0.0, 0.0, HalfHeight + 1.0), {{EOfficeWorkerSlot::Body, TEXT("M1")}});
		}

		/** With 1000 health. */
		void SpawnPlayer(const FVector& Floor)
		{
			Player = Spawn<ACharacter>(ACharacter::StaticClass(), Floor + FVector(0.0, 0.0, 100.0));
			F.World->SpawnActor<APlayerController>()->Possess(Player);
			UAbilitySystemComponent* Asc = NewObject<UAbilitySystemComponent>(Player);
			Asc->RegisterComponent();
			Asc->InitAbilityActorInfo(Player, Player);
			Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Player));
			NewObject<UGasDamageReceiverComponent>(Player)->RegisterComponent();
			PlayerHealth = NewObject<UHealthComponent>(Player);
			PlayerHealth->MaxHealth = 1000.f;
			PlayerHealth->RegisterComponent();
		}

		/** Uses the ability on whom the parasite is after, as its tree would. */
		bool Use(const FGameplayTag Tag) const { return Parasite->GetAbilities()->Use(Tag, Parasite->ChooseTarget()); }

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
			const AEnemyAIController* Controller = Cast<AEnemyAIController>(Parasite->GetController());
			return Controller && Controller->GetActiveStateNames().Contains(FName(State));
		}
	};
}

#endif
