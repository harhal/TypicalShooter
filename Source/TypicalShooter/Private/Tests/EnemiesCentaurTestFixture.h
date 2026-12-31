// The centaur boss as authored (BP_Boss_Centaur) in a bare world, for its tests.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyAIController.h"
#include "Enemies/Types/EnemyCentaur.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TileTestContent.h"

namespace CentaurTest
{
	inline UClass* LoadBossClass()
	{
		return LoadClass<AEnemyCentaur>(nullptr, TEXT("/Game/Enemies/Blueprints/Tier1/Common/Common/BP_Boss_Centaur.BP_Boss_Centaur_C"));
	}

	inline const ACharacter* GetPlayerDefaults()
	{
		const UClass* Class = LoadClass<ACharacter>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
		return Class ? Class->GetDefaultObject<ACharacter>() : nullptr;
	}

	/** The boss on a floor at the origin, facing +X; bWithAI: led by its own controller. */
	inline AEnemyCentaur* Spawn(const ShootingTest::FWorldFixture& F, const bool bWithAI)
	{
		UClass* Class = LoadBossClass();
		if (!Class)
		{
			return nullptr;
		}
		EnemiesTest::AddNavigation(F);
		EnemiesTest::SpawnFloor(F);
		const float Height = Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight();
		const FTransform Transform(FVector(0.0, 0.0, Height + 2.0));
		AEnemyCentaur* Boss = F.World->SpawnActorDeferred<AEnemyCentaur>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Boss->AutoPossessAI = bWithAI ? EAutoPossessAI::PlacedInWorldOrSpawned : EAutoPossessAI::Disabled;
		Boss->FinishSpawning(Transform);
		return Boss;
	}

	/** A character of a player standing at Location. */
	inline ACharacter* SpawnPlayer(const ShootingTest::FWorldFixture& F, const FVector& Location)
	{
		APlayerController* Controller = F.World->SpawnActor<APlayerController>();
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ACharacter* Player = F.World->SpawnActor<ACharacter>(Location + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
		Controller->Possess(Player);
		return Player;
	}

	/** Player dies for the rest of the run; its body stays. */
	inline void Kill(ACharacter& Player)
	{
		UPlayerLifeComponent* Life = NewObject<UPlayerLifeComponent>(&Player);
		Life->RegisterComponent();
		Life->Die();
	}

	/** The way out from the boss on the side where Tank is. */
	inline FVector SideOf(const AEnemyCentaur& Boss, const USceneComponent& Tank)
	{
		const FVector Right = Boss.GetActorRightVector();
		return Right * FMath::Sign((Tank.GetComponentLocation() - Boss.GetActorLocation()) | Right);
	}

	/** Its loose armour is still on (the third phase drops it). */
	inline bool IsInArmour(AEnemyCentaur& Boss)
	{
		const USkeletalMeshComponent* Armour = FindObjectFast<USkeletalMeshComponent>(&Boss, TEXT("Armour"));
		return Armour && Armour->IsVisible();
	}

	/** The run's cover of Kind standing at Location. */
	inline ALevelCover* SpawnCover(const ShootingTest::FWorldFixture& F, const ELevelCoverKind Kind, const FVector& Location)
	{
		const FTransform Transform(Location);
		ALevelCover* Cover = F.World->SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
		Cover->SetKind(Kind);
		Cover->FinishSpawning(Transform);
		return Cover;
	}
}

#endif
