// Tests for the animation blueprint of the summoner's body, ABP_HumanResources (Docs/Features/SummonerBody.md R5, R6, R8, R10),
// in BP_Enemy_Summoner: the clip follows the ritual, the flight and the death; a hit rocks the pose around the pelvis away from
// the shooter, never far, and what hangs on the body is late.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/EnemySummoner.h"
#include "Enemies/Types/SummonerBodyComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesTypesSummonerAnimationTest
{
	constexpr float Frame = 1.f / 60.f;

	/** Held in the air at Location, without AI. */
	AEnemySummoner* Spawn(const ShootingTest::FWorldFixture& F, const FVector& Location = FVector::ZeroVector)
	{
		const FTransform Transform(Location);
		AEnemySummoner* Summoner = F.World->SpawnActorDeferred<AEnemySummoner>(
			EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Summoner), Transform, nullptr, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Summoner->AutoPossessAI = EAutoPossessAI::Disabled;
		Summoner->FinishSpawning(Transform);
		Summoner->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
		return Summoner;
	}

	/** The bone in the summoner's own space: X its front, Z from the capsule's centre. */
	FTransform Bone(const AEnemySummoner& Summoner, const TCHAR* Name)
	{
		return Summoner.GetMesh()->GetSocketTransform(Name).GetRelativeTransform(Summoner.GetActorTransform());
	}

	double Between(const AEnemySummoner& Summoner, const TCHAR* A, const TCHAR* B)
	{
		return FVector::Dist(Bone(Summoner, A).GetLocation(), Bone(Summoner, B).GetLocation());
	}

	/** How far ahead of the pelvis the chest is. */
	double Lean(const AEnemySummoner& Summoner)
	{
		return Bone(Summoner, TEXT("spine_02")).GetLocation().X - Bone(Summoner, TEXT("pelvis")).GetLocation().X;
	}

	/** Two summoners playing the same clip in step: one is hit, the other shows what the hit changed. */
	struct FRocked
	{
		const ShootingTest::FWorldFixture F{true};
		AEnemySummoner* Hit = Spawn(F);
		AEnemySummoner* Still = Spawn(F, FVector(0.0, 1000.0, 0.0));

		FRocked(const FVector& Direction, const float Damage)
		{
			F.Tick(0.5f);
			Hit->GetBody()->OnHit.Broadcast(Direction, Damage);
		}

		FVector Moved(const TCHAR* Name) const
		{
			return Bone(*Hit, Name).GetLocation() - Bone(*Still, Name).GetLocation();
		}

		double Turned(const TCHAR* Name) const
		{
			return FMath::RadiansToDegrees(Bone(*Hit, Name).GetRotation().AngularDistance(Bone(*Still, Name).GetRotation()));
		}

		double Peak(const float Seconds) const
		{
			double Most = 0.0;
			for (float Time = 0.f; Time < Seconds; Time += Frame)
			{
				F.Tick(Frame);
				Most = FMath::Max(Most, Turned(TEXT("pelvis")));
			}
			return Most;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerRitualAndDeathTest, "TypicalShooter.Enemies.Types.SummonerBody.RitualAndDeath", ShootingTest::Flags)
bool FEnemiesTypesSummonerRitualAndDeathTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemySummoner* Summoner = Spawn(F);
	const AEnemyCharacter* Target = EnemiesTest::SpawnEnemy(F, FVector(800.f, 0.f, 0.f));
	const auto Megaphone = [Summoner]() { return Between(*Summoner, TEXT("megaphone"), TEXT("head")); };
	const auto Ritual = [&F, Summoner, Target]()
	{
		Summoner->UpdateAttack(Target, true);
		F.Tick(1.f);
	};
	F.Tick(0.5f);
	const double CalmMegaphone = Megaphone();
	const double CalmLean = Lean(*Summoner);
	const double CalmHead = Bone(*Summoner, TEXT("head")).GetLocation().Z;

	Ritual();
	TestTrue(FString::Printf(TEXT("The ritual: the megaphone at the mouth (%.1f, was %.1f cm)"), Megaphone(), CalmMegaphone),
		Summoner->IsInRitual() && Megaphone() < CalmMegaphone - 5.0);
	F.Tick(Summoner->RitualTime + 2.f);
	TestTrue(FString::Printf(TEXT("Summoned: lowered again (%.1f cm)"), Megaphone()), Megaphone() > CalmMegaphone - 3.0);
	F.Tick(Summoner->RitualCooldown);
	Ritual();
	Summoner->StopAttack();
	F.Tick(2.f);
	TestTrue(FString::Printf(TEXT("A broken ritual lowers it too (%.1f cm)"), Megaphone()), Megaphone() > CalmMegaphone - 3.0);

	for (int32 Step = 0; Step < 60; ++Step)
	{
		Summoner->GetCharacterMovement()->Velocity = FVector(Summoner->GetCharacterMovement()->MaxWalkSpeed, 0.0, 0.0);
		F.Tick(Frame);
	}
	TestTrue(FString::Printf(TEXT("Flies leaning forward (%.1f, was %.1f cm)"), Lean(*Summoner), CalmLean), Lean(*Summoner) > CalmLean + 3.0);
	Summoner->GetCharacterMovement()->StopMovementImmediately();
	F.Tick(3.f);
	TestTrue(FString::Printf(TEXT("Stops upright (%.1f cm)"), Lean(*Summoner)), FMath::Abs(Lean(*Summoner) - CalmLean) < 3.0);

	const UAnimSequenceBase* Death = LoadObject<UAnimSequenceBase>(nullptr,
		TEXT("/Game/Enemies/Animations/Common/Common/Common/A_HumanResources_Death.A_HumanResources_Death"));
	TestTrue(TEXT("The body stays for the whole death clip"), Death && Summoner->DeathLifeSpan > Death->GetPlayLength());
	EnemiesTest::Hit(Summoner, 10.f * Summoner->GetHealth()->GetMaxHealth());
	F.Tick(Death->GetPlayLength());
	const double Head = Bone(*Summoner, TEXT("head")).GetLocation().Z;
	TestTrue(FString::Printf(TEXT("Dead: she lies (the head at %.0f, was %.0f cm)"), Head, CalmHead), Summoner->IsDead() && Head < CalmHead - 100.0);
	TestTrue(TEXT("... the megaphone fell out of the hand"), Between(*Summoner, TEXT("megaphone"), TEXT("hand_l")) > 20.0);
	TestFalse(TEXT("... by the clip, not a ragdoll"), Summoner->GetDeathRagdoll()->IsRagdolling());

	const AEnemySummoner* Found = Spawn(F, FVector(0.0, 1000.0, 0.0));
	F.Tick(0.1f);
	Found->GetBody()->OnStateChanged.Broadcast(ESummonerBodyState::Death, true);
	F.Tick(0.3f);
	const double FoundHead = Bone(*Found, TEXT("head")).GetLocation().Z;
	TestTrue(FString::Printf(TEXT("Seen for the first time already dead: lies at once (the head at %.0f cm)"), FoundHead), FoundHead < CalmHead - 100.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesSummonerRocksTest, "TypicalShooter.Enemies.Types.SummonerBody.RocksFromHits", ShootingTest::Flags)
bool FEnemiesTypesSummonerRocksTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesSummonerAnimationTest;
	{
		const FRocked FromFront(FVector(-1.0, 0.0, 0.0), 5.f);
		TestTrue(TEXT("Both play the same pose before the hit shows"), FromFront.Turned(TEXT("pelvis")) < 0.1);
		FromFront.F.Tick(0.15f);
		const FVector Head = FromFront.Moved(TEXT("head"));
		TestTrue(FString::Printf(TEXT("A shot from the front throws the head back (%s)"), *Head.ToString()),
			Head.X < -1.0 && FMath::Abs(Head.Y) < 0.5);
		TestTrue(TEXT("... around the pelvis"), FromFront.Moved(TEXT("pelvis")).IsNearlyZero(0.1));
		const double Pelvis = FromFront.Turned(TEXT("pelvis"));
		for (const TCHAR* Late : {TEXT("head"), TEXT("tail_01"), TEXT("coat_l_f_01"), TEXT("coat_r_s_01"), TEXT("coat_l_b_01"), TEXT("badge_01")})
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
