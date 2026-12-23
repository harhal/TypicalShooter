// Shared scene for the enemy cover tests: a lone enemy, the player, one arena cover between them.

#pragma once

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
#include "TileTestContent.h"
#include "Tests/TestEnemies.h"

namespace EnemiesCoverTest
{
	/** A half cover lowered to about a metre: what enemies crouch behind. */
	inline constexpr float LowCoverHeight = 110.f;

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
	 * 700 cm along +X, a slab (half by default) between them next to the enemy: its spots on the enemy's side are about
	 * 680 cm from the player; a full slab's ends are 65 cm off its middle, the peek points past them 195 cm.
	 */
	struct FScene
	{
		const ShootingTest::FWorldFixture& F;
		AEnemyCharacter* Enemy = nullptr;
		AEnemyAIController* Controller = nullptr;
		ACharacter* Player = nullptr;
		ALevelCover* Cover = nullptr;

		FScene(const ShootingTest::FWorldFixture& InF, const EEnemyCoverUse PressureUse,
			const ELevelCoverKind Kind = ELevelCoverKind::DestructibleHalf) : F(InF)
		{
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
			const FTransform CoverTransform(FRotator::ZeroRotator, FVector(100.f, 0.f, 0.f));
			Cover = F.World->SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), CoverTransform);
			// Low cover (enemies crouch behind it): the level's half cover stands full height for now (TileOccupancy R6).
			Cover->HalfHeight = EnemiesCoverTest::LowCoverHeight;
			Cover->SetKind(Kind);
			Cover->FinishSpawning(CoverTransform);

			const FTransform Transform(FRotator::ZeroRotator, FVector(-60.f, -250.f, 100.f));
			Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(ATestEnemy::StaticClass(), Transform, nullptr, nullptr,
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
				Controller->UpdatePosition(TestEnemies::StandSettings());
				Controller->UpdateFire();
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

#endif
