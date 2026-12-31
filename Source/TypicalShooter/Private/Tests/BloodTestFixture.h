// Shared by the tests of blood: their own rules in place of the project's, and somebody who bleeds.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Blood/BleedingComponent.h"
#include "Blood/BloodPuddleSubsystem.h"
#include "Blood/BloodRules.h"
#include "Blood/BloodSettings.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestBloodPuddle.h"
#include "UObject/StrongObjectPtr.h"

namespace BloodTest
{
	/** While it lives the game plays by its rules: 25 health a portion, puddles from a fifth of a portion, at most 5 of them. */
	struct FRulesScope
	{
		TStrongObjectPtr<UBloodRules> Rules{NewObject<UBloodRules>()};
		const TSoftObjectPtr<UBloodRules> Before = GetDefault<UBloodSettings>()->Rules;

		FRulesScope()
		{
			Rules->Prices.Wound = 25.f;
			Rules->Prices.Bite = 20.f;
			Rules->Prices.Donation = 25.f;
			Rules->Prices.Injection = 10.f;
			Rules->Prices.Station = 15.f;
			Rules->PuddleClass = ATestBloodPuddle::StaticClass();
			Rules->SmallestSpill = 0.2f;
			Rules->MergeDistance = 100.f;
			Rules->ScatterDistance = 80.f;
			Rules->FloorReach = 500.f;
			Rules->MaxPuddles = 5;
			GetMutableDefault<UBloodSettings>()->Rules = Rules.Get();
		}

		~FRulesScope() { GetMutableDefault<UBloodSettings>()->Rules = Before; }
	};

	/** Somebody with Asc gets 1000 health and bleeds when hurt. */
	inline UHealthComponent* GiveBlood(AActor& Owner, UAbilitySystemComponent& Asc)
	{
		Asc.InitAbilityActorInfo(&Owner, &Owner);
		Asc.AddSpawnedAttribute(NewObject<UHealthAttributeSet>(&Owner));
		NewObject<UGasDamageReceiverComponent>(&Owner)->RegisterComponent();
		UHealthComponent* Health = NewObject<UHealthComponent>(&Owner);
		Health->MaxHealth = 1000.f;
		Health->RegisterComponent();
		NewObject<UBleedingComponent>(&Owner)->RegisterComponent();
		return Health;
	}

	/** A playing world with a floor and somebody with 1000 health who bleeds, 100 cm over it. */
	struct FBleeding
	{
		const FRulesScope Scope;
		const ShootingTest::FWorldFixture F{true};
		AActor* Wounded = nullptr;
		UHealthComponent* Health = nullptr;

		FBleeding()
		{
			EnemiesTest::SpawnFloor(F);
			UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
			Wounded = Asc->GetOwner();
			USceneComponent* Root = NewObject<USceneComponent>(Wounded);
			Wounded->SetRootComponent(Root);
			Root->RegisterComponent();
			Health = GiveBlood(*Wounded, *Asc);
			MoveTo(FVector::ZeroVector);
		}

		void MoveTo(const FVector& Floor) const { Wounded->SetActorLocation(Floor + FVector(0.0, 0.0, 100.0)); }
		void Hurt(const float Amount) const { EnemiesTest::Hit(Wounded, Amount); }

		UBloodPuddleSubsystem& Blood() const { return *F.World->GetSubsystem<UBloodPuddleSubsystem>(); }

		/** Portions in every puddle, the oldest first. */
		TArray<float> Portions() const
		{
			TArray<float> Found;
			for (const ABloodPuddle* Puddle : Blood().GetPuddles())
			{
				Found.Add(Puddle->GetPortions());
			}
			return Found;
		}

		float Total() const
		{
			float Sum = 0.f;
			for (const float Amount : Portions())
			{
				Sum += Amount;
			}
			return Sum;
		}
	};
}

#endif
