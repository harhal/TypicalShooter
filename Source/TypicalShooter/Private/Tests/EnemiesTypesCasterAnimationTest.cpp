// Tests for the animation blueprint of the caster's body, ABP_CoachAffirmator (Docs/Features/CasterBody.md R7, R8, R10, R11), in
// BP_Enemy_Caster: the clip follows the mark, the flight and the death; a hit rocks the pose with the platform around the
// pelvis away from the shooter, never far, and what hangs on it is late.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Enemies/Abilities/EnemyMarkAbility.h"
#include "Enemies/Types/EnemyBodyStateComponent.h"
#include "Enemies/Types/EnemyCaster.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesTypesCasterAnimationTest
{
	using RockedEnemies::Bone;
	using RockedEnemies::Frame;

	AEnemyCaster* Spawn(const ShootingTest::FWorldFixture& F, const FVector& Location = FVector::ZeroVector)
	{
		return RockedEnemies::Spawn<AEnemyCaster>(F, EnemyTypesTestContent::Caster, Location);
	}

	double HeightOf(const AEnemyCaster& Caster, const TCHAR* Name)
	{
		return Bone(Caster, Name).GetLocation().Z;
	}

	/** How far ahead of the pelvis the chest is. */
	double Lean(const AEnemyCaster& Caster)
	{
		return Bone(Caster, TEXT("spine_02")).GetLocation().X - Bone(Caster, TEXT("pelvis")).GetLocation().X;
	}

	/** Alive: 1, gone out: 0. */
	double Halo(const AEnemyCaster& Caster)
	{
		return Bone(Caster, TEXT("halo")).GetScale3D().GetAbsMax();
	}

	struct FRocked : RockedEnemies::TRocked<AEnemyCaster>
	{
		FRocked(const FVector& Direction, const float Damage)
			: TRocked(EnemyTypesTestContent::Caster, TEXT("pelvis"), Direction, Damage) {}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterMarkAndDeathTest, "TypicalShooter.Enemies.Types.CasterBody.MarkAndDeath", ShootingTest::Flags)
bool FEnemiesTypesCasterMarkAndDeathTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesCasterAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCaster* Caster = Spawn(F);
	AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	const auto Hands = [Caster]() { return FMath::Min(HeightOf(*Caster, TEXT("hand_l")), HeightOf(*Caster, TEXT("hand_r"))); };
	const UEnemyMarkAbility* Ability = TestEnemies::Ability<UEnemyMarkAbility>(*Caster, EnemyTags::Ability_Mark);
	const auto Mark = [&F, Caster, Target, Ability]()
	{
		Caster->GetAbilities()->Use(EnemyTags::Ability_Mark, Target);
		F.Tick(0.8f * Ability->MarkDelay);
	};
	F.Tick(0.5f);
	const double CalmHands = Hands();
	const double CalmLean = Lean(*Caster);
	const double CalmPlatform = HeightOf(*Caster, TEXT("platform"));
	const double CalmHalo = Halo(*Caster);

	Mark();
	TestTrue(FString::Printf(TEXT("The mark ripens: both hands up (%.1f, were %.1f cm)"), Hands(), CalmHands),
		Caster->GetBody()->GetState() == EEnemyBodyState::Ability && Hands() > CalmHands + 15.0);
	F.Tick(2.f);
	TestTrue(FString::Printf(TEXT("Cast: lowered again (%.1f cm)"), Hands()), Hands() < CalmHands + 5.0);
	F.Tick(Ability->Cooldown);
	Mark();
	Caster->StopAttack();
	F.Tick(2.f);
	TestTrue(FString::Printf(TEXT("A broken mark lowers them too (%.1f cm)"), Hands()), Hands() < CalmHands + 5.0);

	for (int32 Step = 0; Step < 60; ++Step)
	{
		Caster->GetCharacterMovement()->Velocity = FVector(Caster->GetCharacterMovement()->MaxWalkSpeed, 0.0, 0.0);
		F.Tick(Frame);
	}
	TestTrue(FString::Printf(TEXT("Flies leaning forward (%.1f, was %.1f cm)"), Lean(*Caster), CalmLean), Lean(*Caster) > CalmLean + 3.0);
	Caster->GetCharacterMovement()->StopMovementImmediately();
	F.Tick(3.f);
	TestTrue(FString::Printf(TEXT("Stops upright (%.1f cm)"), Lean(*Caster)), FMath::Abs(Lean(*Caster) - CalmLean) < 3.0);

	const UAnimSequenceBase* Death = LoadObject<UAnimSequenceBase>(nullptr,
		TEXT("/Game/Enemies/Animations/Common/Common/Common/A_CoachAffirmator_DeathFall.A_CoachAffirmator_DeathFall"));
	TestTrue(TEXT("The body stays for the whole death clip"), Death && Caster->DeathLifeSpan > Death->GetPlayLength());
	EnemiesTest::Hit(Caster, 10.f * Caster->GetHealth()->GetMaxHealth());
	F.Tick(Death->GetPlayLength());
	const auto Fallen = [CalmPlatform](const AEnemyCaster& Dead) { return HeightOf(Dead, TEXT("platform")) < CalmPlatform - 15.0; };
	TestTrue(FString::Printf(TEXT("Dead: the platform fell (at %.0f, was %.0f cm)"), HeightOf(*Caster, TEXT("platform")), CalmPlatform),
		Caster->IsDead() && Fallen(*Caster));
	TestTrue(FString::Printf(TEXT("... the halo went out (%.2f, was %.2f)"), Halo(*Caster), CalmHalo), Halo(*Caster) < 0.1 && CalmHalo > 0.9);
	TestFalse(TEXT("... by the clip, not a ragdoll"), Caster->GetDeathRagdoll()->IsRagdolling());

	const FQuat Lying = Bone(*Caster, TEXT("pelvis")).GetRotation();
	Caster->GetBody()->OnHit.Broadcast(FVector::BackwardVector, 50.f);
	F.Tick(0.2f);
	const double Rocked = FMath::RadiansToDegrees(Lying.AngularDistance(Bone(*Caster, TEXT("pelvis")).GetRotation()));
	TestTrue(FString::Printf(TEXT("A hit does not rock the dead body (%.1f deg)"), Rocked), Rocked < 1.0);

	const AEnemyCaster* Found = Spawn(F, FVector(0.0, 1000.0, 0.0));
	F.Tick(0.1f);
	Found->GetBody()->OnStateChanged.Broadcast(EEnemyBodyState::Death, true);
	F.Tick(0.3f);
	TestTrue(TEXT("Seen for the first time already dead: on the floor at once"), Fallen(*Found) && Halo(*Found) < 0.1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterRocksTest, "TypicalShooter.Enemies.Types.CasterBody.RocksFromHits", ShootingTest::Flags)
bool FEnemiesTypesCasterRocksTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesCasterAnimationTest;
	{
		const FRocked FromFront(FVector(-1.0, 0.0, 0.0), 5.f);
		TestTrue(TEXT("Both play the same pose before the hit shows"), FromFront.Turned(TEXT("pelvis")) < 0.1);
		FromFront.F.Tick(0.15f);
		const FVector Head = FromFront.Moved(TEXT("head"));
		TestTrue(FString::Printf(TEXT("A shot from the front throws the head back (%s)"), *Head.ToString()),
			Head.X < -1.0 && FMath::Abs(Head.Y) < 0.5);
		TestTrue(TEXT("... around the pelvis"), FromFront.Moved(TEXT("pelvis")).IsNearlyZero(0.1));
		const double Pelvis = FromFront.Turned(TEXT("pelvis"));
		TestTrue(TEXT("... together with the platform"), FMath::IsNearlyEqual(FromFront.Turned(TEXT("platform")), Pelvis, 0.1));
		for (const TCHAR* Late : {TEXT("head"), TEXT("censer_01"), TEXT("clasp_tassel"), TEXT("tassel_l_01"), TEXT("tassel_l_02"),
			TEXT("tassel_l_03"), TEXT("tassel_r_01"), TEXT("tassel_r_02"), TEXT("tassel_r_03")})
		{
			const double Turned = FromFront.Turned(Late);
			TestTrue(FString::Printf(TEXT("... %s is late (%.2f of %.2f deg)"), Late, Turned, Pelvis), Turned < 0.8 * Pelvis);
		}
		FromFront.F.Tick(6.f);
		TestTrue(FString::Printf(TEXT("... and it dies out (%.2f deg)"), FromFront.Turned(TEXT("pelvis"))), FromFront.Turned(TEXT("pelvis")) < 0.5);
	}
	const FRocked FromLeft(FVector(0.0, 1.0, 0.0), 5.f);
	FromLeft.F.Tick(0.15f);
	TestTrue(TEXT("A shot from the left throws it to the right"), FromLeft.Moved(TEXT("head")).Y > 1.0);

	const double Weak = FRocked(FVector(-1.0, 0.0, 0.0), 2.f).Peak(1.f);
	const double Strong = FRocked(FVector(-1.0, 0.0, 0.0), 5.f).Peak(1.f);
	const double Huge = FRocked(FVector(-1.0, 0.0, 0.0), 1000.f).Peak(2.f);
	TestTrue(FString::Printf(TEXT("The harder the hit, the further (%.1f, %.1f deg)"), Weak, Strong), Strong > 1.5 * Weak && Weak > 0.0);
	TestTrue(FString::Printf(TEXT("... but less than the buffer's 12 degrees (%.1f)"), Huge), Huge > Strong && Huge < 12.0);
	return true;
}

#endif
