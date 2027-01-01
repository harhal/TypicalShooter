// The demons' masks distort for the time of an attack (Docs/Features/DemonMasks.md R5, R6), in the hand-edited blueprints: a quick snap
// with a small overshoot, held while the attack lasts; its end, a break, a stagger and the death bring the benevolent mask back.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Tests/DemonMaskLook.h"
#include "Tests/EnemyBodyBlueprint.h"

namespace EnemiesTypesMaskTest
{
	constexpr float Frame = 1.f / 60.f;
	/** The snap is over by then, there or back. */
	constexpr float Settled = 0.3f;

	struct FDemon
	{
		const TCHAR* Name;
		FGameplayTag Attack;
		EEnemyTelegraphKind Sign;
		/** Its attack comes to an end by itself. */
		bool bEnds;
	};

	/** A demon in its attack, somebody to aim it at in front. */
	struct FAttack
	{
		ShootingTest::FWorldFixture F{true};
		AEnemyCharacter* Demon = nullptr;
		const USkeletalMeshComponent* Mask = nullptr;
		FGameplayTag Tag;

		FAttack(FAutomationTestBase& Test, const FDemon& Type)
			: Tag(Type.Attack)
		{
			EnemiesTest::SpawnFloor(F)->SetActorLocation(FVector(0.0, 0.0, -100.0));
			Demon = EnemyBodyBlueprint::Spawn(F, Type.Name);
			Mask = DemonMaskLook::Find(*Demon);
			AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(500.0, 0.0, -100.0));
			F.Tick(0.1f);
			Test.TestTrue(FString::Printf(TEXT("%s attacks"), Type.Name), Demon->GetAbilities()->Use(Tag, Target));
		}

		bool IsAttacking() const { return Demon->GetAbilities()->IsUsing(Tag); }
		bool IsAt(const float Value) const
		{
			return FMath::IsNearlyEqual(DemonMaskLook::GetShape(*Mask), Value, 0.001f) && FMath::IsNearlyEqual(DemonMaskLook::GetPaint(*Mask), Value, 0.001f);
		}
	};

	void TestSnap(FAutomationTestBase& Test, const FDemon& Type)
	{
		FAttack A(Test, Type);
		if (!Test.TestNotNull(TEXT("Wears a mask"), A.Mask))
		{
			return;
		}
		bool bOnItsWay = false;
		bool bOneNumber = true;
		float Peak = 0.f;
		for (float Time = 0.f; Time < Settled; Time += Frame)
		{
			A.F.Tick(Frame, Frame);
			const float Shape = DemonMaskLook::GetShape(*A.Mask);
			bOnItsWay |= Shape > 0.01f && Shape < 0.99f;
			bOneNumber &= FMath::IsNearlyEqual(Shape, DemonMaskLook::GetPaint(*A.Mask), 0.001f);
			Peak = FMath::Max(Peak, Shape);
		}
		Test.TestTrue(TEXT("The mask snaps, not jumps"), bOnItsWay);
		Test.TestTrue(FString::Printf(TEXT("... a little too far (%.2f)"), Peak), Peak > 1.01f && Peak < 1.5f);
		Test.TestTrue(TEXT("... its shape and its cracks together"), bOneNumber);
		Test.TestTrue(TEXT("Distorted while it attacks"), A.IsAttacking() && A.IsAt(1.f));
		Test.TestTrue(TEXT("... on the mesh that follows the body"), A.Mask->ActiveMorphTargets.Num() > 0);
		if (Type.bEnds)
		{
			bool bHeld = true;
			for (float Time = 0.f; A.IsAttacking() && Time < 20.f; Time += Frame)
			{
				bHeld &= A.IsAt(1.f);
				A.F.Tick(Frame, Frame);
			}
			Test.TestTrue(TEXT("Held to the end of the attack"), bHeld && !A.IsAttacking());
			A.F.Tick(Settled);
			Test.TestTrue(TEXT("Then benevolent"), A.IsAt(0.f));
		}
	}

	void TestEnd(FAutomationTestBase& Test, const FDemon& Type, const TCHAR* What, const TFunctionRef<void(AEnemyCharacter&)> End)
	{
		FAttack A(Test, Type);
		A.F.Tick(Settled);
		if (A.Mask && Test.TestTrue(FString::Printf(TEXT("%s: distorted before"), What), A.IsAt(1.f)))
		{
			End(*A.Demon);
			A.F.Tick(Settled);
			Test.TestTrue(FString::Printf(TEXT("%s: the mask is benevolent again"), What), A.IsAt(0.f));
		}
	}

	/** Who comes in the middle of the attack sees it distorted at once. */
	void TestAppears(FAutomationTestBase& Test, const FDemon& Type)
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyCharacter* Demon = F.World->SpawnActorDeferred<AEnemyCharacter>(EnemyTypesTestContent::LoadTypeClass(Type.Name),
			FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Demon->AutoPossessAI = EAutoPossessAI::Disabled;
		Demon->FindComponentByClass<UEnemyTelegraphComponent>()->Start(Type.Sign, 10.f);
		Demon->FinishSpawning(FTransform::Identity);
		const USkeletalMeshComponent* Mask = DemonMaskLook::Find(*Demon);
		Test.TestTrue(TEXT("Seen for the first time in its attack: distorted at once"),
			Mask && DemonMaskLook::GetShape(*Mask) == 1.f && DemonMaskLook::GetPaint(*Mask) == 1.f);
	}

	bool TestDemon(FAutomationTestBase& Test, const FDemon& Type)
	{
		TestSnap(Test, Type);
		TestEnd(Test, Type, TEXT("Broken"), [](AEnemyCharacter& Demon) { Demon.StopAttack(); });
		TestEnd(Test, Type, TEXT("Staggered"), [](AEnemyCharacter& Demon) { EnemiesTest::Hit(&Demon, 0.4f * Demon.GetHealth()->GetMaxHealth()); });
		TestEnd(Test, Type, TEXT("Dead"), [](AEnemyCharacter& Demon) { EnemiesTest::Hit(&Demon, 100000.f); });
		TestAppears(Test, Type);
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMaskBufferTest, "TypicalShooter.Enemies.Types.Mask.BufferLinks", ShootingTest::Flags)
bool FEnemiesTypesMaskBufferTest::RunTest(const FString& Parameters)
{
	return EnemiesTypesMaskTest::TestDemon(*this, {EnemyTypesTestContent::Buffer, EnemyTags::Ability_Link, EEnemyTelegraphKind::Link, false});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMaskSummonerTest, "TypicalShooter.Enemies.Types.Mask.SummonerSummons", ShootingTest::Flags)
bool FEnemiesTypesMaskSummonerTest::RunTest(const FString& Parameters)
{
	return EnemiesTypesMaskTest::TestDemon(*this, {EnemyTypesTestContent::Summoner, EnemyTags::Ability_Ritual, EEnemyTelegraphKind::Ritual, true});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMaskCasterTest, "TypicalShooter.Enemies.Types.Mask.CasterMarks", ShootingTest::Flags)
bool FEnemiesTypesMaskCasterTest::RunTest(const FString& Parameters)
{
	return EnemiesTypesMaskTest::TestDemon(*this, {EnemyTypesTestContent::Caster, EnemyTags::Ability_Mark, EEnemyTelegraphKind::Mark, true});
}

#endif
