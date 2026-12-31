// A weapon item that shoots at a dummy, for the tests of the attack and its explosion.

#pragma once

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "Tests/TestShooting.h"

namespace ItemAttackTest
{
	using namespace ItemBuildFixture;

	/** Damage 10, 40 heat per shot of 100, does not cool, a shot every 0.1 s; a power port on the right. */
	inline FItem MakeGun()
	{
		FItem Gun(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Power")) });
		Gun.Own(TEXT("Damage"), 10.f);
		Gun.Own(TEXT("HeatPerShot"), 40.f);
		Gun.Own(TEXT("MaxHeat"), 100.f);
		Gun.Own(TEXT("Cooling"), 0.f);
		Gun.Own(TEXT("BurstInterval"), 0.1f);
		return Gun;
	}

	inline FItem MakeAmplifier()
	{
		FItem Amplifier(TEXT("Power"), {});
		Amplifier.Give(TEXT("Damage"), 5.f);
		return Amplifier;
	}

	/** The owner at the origin looks along +X at a dummy; the gun lies in the weapon slot and its attack is given. */
	struct FAttackFixture : FAbilityFixture
	{
		UInventoryItem* Gun = nullptr;
		ATestDummy* Dummy = nullptr;
		FGameplayAbilitySpecHandle Attack;

		explicit FAttackFixture(const FItem& GunItem) : FAbilityFixture(GunItem)
		{
			World->SetBegunPlay(true);
			Dummy = World->SpawnActor<ATestDummy>(FVector(500.f, 0.f, 0.f), FRotator::ZeroRotator);
			Gun = Put(GunItem, 0, 0);
			Attack = Asc->GiveAbility(FGameplayAbilitySpec(UTestItemAttackAbility::StaticClass(), 1, INDEX_NONE, Gun));
		}

		~FAttackFixture() { World->SetBegunPlay(false); }

		bool Pull(const bool bHold = false) const
		{
			Asc->FindAbilitySpecFromHandle(Attack)->InputPressed = bHold;
			return Asc->TryActivateAbility(Attack);
		}

		UTestItemAttackAbility* GetAttack() const
		{
			const FGameplayAbilitySpec* Spec = Asc->FindAbilitySpecFromHandle(Attack);
			return Spec ? Cast<UTestItemAttackAbility>(Spec->GetPrimaryInstance()) : nullptr;
		}

		bool IsFiring() const { return Asc->FindAbilitySpecFromHandle(Attack)->IsActive(); }
		float Lost() const { return Dummy->GetTotalDamageTaken(); }

		void Tick(const float Seconds) const
		{
			constexpr float Step = 1.f / 60.f;
			for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
			{
				++GFrameCounter;
				World->Tick(LEVELTICK_All, Step);
			}
		}
	};
}

#endif
