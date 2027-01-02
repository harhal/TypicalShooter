// Attack cycles of the enemy types in the balance lab (BalanceLab R12): every type attacks a standing target in a bare world,
// the hits are compared with the predicted ones.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "BalanceLab/BalanceEnemy.h"
#include "BalanceLab/BalanceEnemyFire.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Abilities/EnemyTieStingAbility.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemySummoner.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TestEnemies.h"

namespace BalanceLabEnemyTypesTest
{
	constexpr int32 Level = 20;

	struct FHit
	{
		float Time = 0.f;
		float Damage = 0.f;
	};

	/** Starts whatever attack the enemy has as soon as it can. */
	void Attack(AEnemyCharacter& Enemy, AActor* Target)
	{
		for (const TSubclassOf<UEnemyAbility>& Ability : Enemy.GetAbilities()->Abilities)
		{
			Enemy.GetAbilities()->Use(Ability.GetDefaultObject()->GetAssetTags().First(), Target);
		}
	}

	/** Hits a target Distance away takes for Seconds from the moment the enemy may attack. */
	TArray<FHit> AttackInGame(UClass* Class, const float Distance, const float Seconds)
	{
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		const FTransform Transform(FVector(0.f, 0.f, 100.f));
		AEnemyCharacter* Spawned = F.World->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Spawned->SetEnemyLevel(Level);
		Spawned->AutoPossessAI = EAutoPossessAI::Disabled; // the test attacks for it
		Spawned->GetCharacterMovement()->bRunPhysicsWithNoController = true;
		Spawned->FinishSpawning(Transform);
		const TWeakObjectPtr<AEnemyCharacter> Enemy = Spawned; // a kamikaze is gone after its blast
		ACharacter* Target = F.World->SpawnActor<ACharacter>(FVector(Distance, 0.f, 100.f), FRotator::ZeroRotator);
		F.World->SpawnActor<APlayerController>()->Possess(Target); // the scavenger holds humans only, the tie parasite strikes players only
		USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
		Receiver->MaxDurability = 5000.f;
		Receiver->RegisterComponent();
		UAbilitySystemComponent* Asc = NewObject<UAbilitySystemComponent>(Target); // plasma is a status of it
		Asc->RegisterComponent();
		Asc->InitAbilityActorInfo(Target, Target);
		F.Tick(0.3f);
		Enemy->GetAbilities()->Use(EnemyTags::Ability_TakeOff, Target); // the drone, nobody else
		F.Tick(0.5f);

		TArray<FHit> Hits;
		constexpr float Step = 0.002f;
		float Durability = Receiver->GetDurability();
		for (int32 Frame = 1; Frame * Step <= Seconds; ++Frame)
		{
			if (Enemy.IsValid() && !Enemy->IsDead())
			{
				Attack(*Enemy, Target);
			}
			F.Tick(Step * 0.5f, Step);
			if (const float Left = Receiver->GetDurability(); Left < Durability)
			{
				Hits.Add({ Frame * Step, Durability - Left });
				Durability = Left;
			}
		}
		return Hits;
	}

	/** Compares two attacks and more; the last moments are left out: a hit may fall on either side of the end. */
	void Compare(FAutomationTestBase& Test, UClass* Class, const float Distance, const float Seconds, const float TimeTolerance = 0.06f)
	{
		const FString Name = Class->GetName();
		const FBalanceEnemy Enemy = BalanceEnemies::Resolve(Class, Level);
		FBalanceEnemyFire Fire(MakeArrayView(&Enemy, 1));
		TArray<FHit> Predicted;
		while (const TOptional<FBalanceHit> Hit = Fire.Step(Seconds + 0.5f)) // a hit right at the end counts in the game
		{
			Predicted.Add({ Hit->Time, Hit->Damage->GetTotal() });
		}
		const TArray<FHit> Hits = AttackInGame(Class, Distance, Seconds);
		if (!Test.TestTrue(*(Name + TEXT(": it hits in the game")), !Hits.IsEmpty())
			|| !Test.TestTrue(*(Name + TEXT(": all hits are predicted")), Predicted.Num() >= Hits.Num()))
		{
			return;
		}
		for (int32 Index = 0; Index < Hits.Num(); ++Index)
		{
			Test.TestEqual(*FString::Printf(TEXT("%s: time of hit %d"), *Name, Index + 1), Predicted[Index].Time, Hits[Index].Time, TimeTolerance);
			Test.TestEqual(*FString::Printf(TEXT("%s: damage of hit %d"), *Name, Index + 1), Predicted[Index].Damage, Hits[Index].Damage,
				0.05f * Hits[Index].Damage);
		}
		if (Predicted.Num() > Hits.Num())
		{
			Test.TestTrue(*(Name + TEXT(": no extra hits are predicted")), Predicted[Hits.Num()].Time > Seconds - TimeTolerance);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabSurvivalEnemyTypesTest, "TypicalShooter.BalanceLab.Survival.EnemyTypes", ShootingTest::Flags)
bool FBalanceLabSurvivalEnemyTypesTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabEnemyTypesTest;
	Compare(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::CyberDog), 100.f, 6.f);
	Compare(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger), 100.f, 6.f);
	// Its flight weaves: the dash is a little shorter or longer.
	Compare(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::ImpDrone), 450.f, 3.f, 0.15f); // the blast, then the pool
	Compare(*this, EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Caster), 900.f, 8.5f);
	UClass* Infected = EnemyTypesTestContent::LoadTypeClass(TEXT("InfectedWorker"));
	const UEnemyTieStingAbility* Strike = UEnemyTieStingAbility::Find(*Infected->GetDefaultObject<AEnemyCharacter>()->GetAbilities(), true);
	if (TestNotNull(TEXT("The strike of the infected worker"), Strike))
	{
		Compare(*this, Infected, 0.9f * Strike->Range, 8.f);
	}

	for (UClass* Class : { ATestEnemyBuffer::StaticClass(), ATestEnemySummoner::StaticClass() })
	{
		TestTrue(*(Class->GetName() + TEXT(": what it does besides damage is marked")), BalanceEnemies::Resolve(Class, Level).bHasUncountedEffects);
	}
	TestFalse(TEXT("The shooter only shoots"), BalanceEnemies::Resolve(ATestEnemy::StaticClass(), Level).bHasUncountedEffects);
	return true;
}

#endif
