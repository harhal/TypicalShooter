// Tests for the controller taking cover (enemy tactics R4, R7, R9): by the class's CoverUse for its role - always, or
// under fire without a token; a destroyed cover sends it to another point.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Coordination/EnemyCoordinationSettings.h"
#include "Enemies/Cover/EnemyCoverSubsystem.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Engine/HitResult.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace EnemiesCoverTakeTest
{
	/** No attack tokens while it lives (an enemy with a token does not run for cover under fire). */
	struct FNoTokens
	{
		FEnemyTokenCountSettings Saved;
		FNoTokens()
		{
			UEnemyCoordinationSettings* Settings = GetMutableDefault<UEnemyCoordinationSettings>();
			Saved = Settings->Tokens;
			Settings->Tokens.MinTokens = 0;
			Settings->Tokens.MaxTokens = 0;
		}
		~FNoTokens() { GetMutableDefault<UEnemyCoordinationSettings>()->Tokens = Saved; }
	};

	/**
	 * A lone enemy (pressure role, band 500-900, the near half 500-700 without a token) at the origin, the player at
	 * 700 cm along +X, a half slab between them next to the enemy: its spots on the enemy's side are 680 cm from the player.
	 */
	struct FScene
	{
		const ShootingTest::FWorldFixture& F;
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		ACharacter* Player = nullptr;
		ALevelCover* Cover = nullptr;

		FScene(const ShootingTest::FWorldFixture& InF, const EEnemyCoverUse PressureUse) : F(InF)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			const FTransform CoverTransform(FRotator::ZeroRotator, FVector(100.f, 0.f, 0.f));
			Cover = F.World->SpawnActorDeferred<ALevelCover>(ALevelCover::StaticClass(), CoverTransform);
			Cover->SetKind(ELevelCoverKind::DestructibleHalf);
			Cover->FinishSpawning(CoverTransform);

			const FTransform Transform(FRotator::ZeroRotator, FVector(-60.f, -250.f, 100.f));
			Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(AEnemyCharacter::StaticClass(), Transform, nullptr, nullptr,
				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->CoverUse.Pressure = PressureUse;
			Enemy->bCanRetreat = false;
			Enemy->GetStagger()->Settings.bEnabled = false;
			Enemy->FinishSpawning(Transform);
			Controller = Cast<AEnemyAIController>(Enemy->GetController());
			APlayerController* PlayerController = F.World->SpawnActor<APlayerController>();
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Player = F.World->SpawnActor<ACharacter>(FVector(700.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			PlayerController->Possess(Player);
		}

		void Run(const float Seconds) const
		{
			for (int32 Frame = 0; Frame < int32(Seconds * 60.f); ++Frame)
			{
				Controller->UpdateTarget();
				Controller->UpdatePosition(FEnemyStandSettings());
				F.Tick(1.f / 60.f);
			}
		}

		UEnemyCoverSubsystem* Registry() const { return F.World->GetSubsystem<UEnemyCoverSubsystem>(); }

		/** Its stand point is a spot of the slab it holds. */
		bool HoldsSlabSpot() const
		{
			const TOptional<FEnemyCoverSpotHandle> Handle = Registry()->GetReservation(Enemy);
			const TOptional<FEnemyCoverSpot> Spot = Handle.IsSet() ? Registry()->FindSpot(*Handle) : TOptional<FEnemyCoverSpot>();
			return Spot.IsSet() && Handle->Cover.Get() == Cover && Spot->Location.Equals(Controller->GetStandPoint(), 60.f);
		}

		void BreakCover() const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, 10000.f);
			Cover->GetDamageReceiver()->ReceiveShotDamage(Damage, FHitResult());
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeAlwaysTest, "TypicalShooter.Enemies.Cover.TakeAlways", ShootingTest::Flags)
bool FEnemiesCoverTakeAlwaysTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTakeTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	TestTrue(TEXT("Stands at a spot of the slab"), S.HoldsSlabSpot());
	TestEqual(TEXT("State: in cover"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	TestTrue(TEXT("Behind the slab, on the far side from the player"), S.Enemy->GetActorLocation().X < 80.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeUnderFireTest, "TypicalShooter.Enemies.Cover.TakeUnderFire", ShootingTest::Flags)
bool FEnemiesCoverTakeUnderFireTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTakeTest::FNoTokens NoTokens;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTakeTest::FScene S(F, EEnemyCoverUse::UnderThreat);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(1.f);
	TestFalse(TEXT("Not threatened: no cover"), S.Registry()->GetReservation(S.Enemy).IsSet());

	EnemiesTest::Hit(S.Enemy, 10.f);
	S.Run(0.1f);
	TestEqual(TEXT("Reason: under fire"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::UnderFire);
	TestTrue(TEXT("Goes to a spot of the slab"), S.HoldsSlabSpot());
	S.Run(3.f);
	TestEqual(TEXT("State: in cover"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeNeverTest, "TypicalShooter.Enemies.Cover.TakeNever", ShootingTest::Flags)
bool FEnemiesCoverTakeNeverTest::RunTest(const FString& Parameters)
{
	const EnemiesCoverTakeTest::FNoTokens NoTokens;
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTakeTest::FScene S(F, EEnemyCoverUse::Never);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(1.f);
	EnemiesTest::Hit(S.Enemy, 10.f);
	S.Run(1.f);
	TestNotEqual(TEXT("Never: fire is no reason"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::UnderFire);
	TestFalse(TEXT("No cover"), S.Registry()->GetReservation(S.Enemy).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCoverTakeDestroyedTest, "TypicalShooter.Enemies.Cover.TakeDestroyed", ShootingTest::Flags)
bool FEnemiesCoverTakeDestroyedTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesCoverTakeTest::FScene S(F, EEnemyCoverUse::Always);
	if (!TestNotNull(TEXT("AI controller"), S.Controller))
	{
		return false;
	}
	S.Run(3.f);
	if (!TestTrue(TEXT("In cover first"), S.HoldsSlabSpot()))
	{
		return false;
	}
	S.BreakCover();
	S.Run(0.1f);
	TestEqual(TEXT("Reason: cover destroyed"), S.Controller->GetLastRepositionReason(), EEnemyRepositionReason::CoverDestroyed);
	TestFalse(TEXT("No reservation left (no other cover)"), S.Registry()->GetReservation(S.Enemy).IsSet());
	TestNotEqual(TEXT("Not in cover"), S.Controller->GetTacticalState(), EEnemyTacticalState::InCover);
	return true;
}

#endif
