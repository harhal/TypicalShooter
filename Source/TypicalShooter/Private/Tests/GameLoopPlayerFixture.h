// A player's health and life in a bare game world, for the tests of death and rebirth.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/HitResult.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopPlayerFixture
{
	struct FPlayer
	{
		UAbilitySystemComponent* Asc = nullptr;
		UGasDamageReceiverComponent* Receiver = nullptr;
		UHealthComponent* Health = nullptr;
		UPlayerLifeComponent* Life = nullptr;
		TSharedRef<int32> Died = MakeShared<int32>(0);

		void Hit(const float Amount) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			Receiver->ReceiveShotDamage(Damage, FHitResult());
		}

		float Value() const { return Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()); }
	};

	/** A playing actor with the player's health setup (refilling, MaxHealth 50) and a life component. */
	inline FPlayer Spawn(const ShootingTest::FWorldFixture& F)
	{
		FPlayer P;
		P.Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
		AActor* Actor = P.Asc->GetOwner();
		P.Asc->InitAbilityActorInfo(Actor, Actor);
		P.Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
		P.Receiver = NewObject<UGasDamageReceiverComponent>(Actor);
		P.Receiver->RegisterComponent();
		P.Health = NewObject<UHealthComponent>(Actor);
		P.Health->MaxHealth = 50.f;
		P.Health->bRefillWhenDepleted = true;
		P.Health->RegisterComponent();
		P.Life = NewObject<UPlayerLifeComponent>(Actor);
		P.Life->RegisterComponent();
		P.Life->GetDiedDelegate().AddLambda([Counter = P.Died](UPlayerLifeComponent&) { ++*Counter; });
		return P;
	}
}

#endif
