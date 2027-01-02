// Shared by the tests of the scavenger: a world with a floor, where places can be claimed, scavengers and stations.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyAIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Recycling/RecyclingBayDefinition.h"
#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"
#include "Recycling/ServiceRobotComponent.h"
#include "SmartObjectComponent.h"
#include "SmartObjectDefinition.h"
#include "SmartObjectSubsystem.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/RecyclingTestFixture.h"
#include "Tests/TestScavenger.h"

namespace ScavengerTest
{
	struct FScene
	{
		const RecyclingTest::FKind Kind;
		TStrongObjectPtr<USmartObjectDefinition> Place{NewObject<USmartObjectDefinition>()};
		const ShootingTest::FWorldFixture F{true};

		FScene()
		{
			Place->DebugAddSlot().BehaviorDefinitions.Add(NewObject<URecyclingBayDefinition>(Place.Get()));
			UWorldSubsystem* Places = F.World->GetSubsystem<USmartObjectSubsystem>();
			Places->OnWorldBeginPlay(*F.World);
			EnemiesTest::AddNavigation(F);
			EnemiesTest::SpawnFloor(F);
		}

		/** Its bay at Floor opens towards -X, robots turn 200 cm in front of it. */
		ARecyclingStation& AddStation(const FVector& Floor) const
		{
			const FTransform At(FRotator(0.0, 180.0, 0.0), Floor);
			ARecyclingStation* Station = F.World->SpawnActorDeferred<ARecyclingStation>(ARecyclingStation::StaticClass(), At);
			Station->Type = Kind.Type.Get();
			Station->TrayClass = AItemsContainer::StaticClass();
			Station->ApproachDistance = 200.f;
			Station->GetPlace().SetDefinition(Place.Get());
			Station->FinishSpawning(At);
			Station->GetTray()->InventoryComponent->SetGridRadius(2);
			return *Station;
		}

		/** With that much scrap in the tank. */
		AEnemyScavenger& AddScavenger(const FVector& Floor, const float Scrap, UClass* Class = ATestEnemyScavenger::StaticClass()) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			AEnemyScavenger* Robot = F.World->SpawnActor<AEnemyScavenger>(Class, Floor + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
			if (!Robot->GetController())
			{
				Robot->SpawnDefaultController();
			}
			Robot->GetCargo()->Add(RecyclingTags::Cargo_Scrap, Scrap);
			return *Robot;
		}

		ACharacter& AddPlayer(const FVector& Floor) const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ACharacter* Player = F.World->SpawnActor<ACharacter>(ACharacter::StaticClass(), Floor + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator, Params);
			F.World->SpawnActor<APlayerController>()->Possess(Player);
			return *Player;
		}

		/** Uses the ability on what the robot is after, as its tree would. */
		static bool Use(const AEnemyScavenger& Robot, const FGameplayTag Tag) { return Robot.GetAbilities()->Use(Tag, Robot.ChooseTarget()); }

		/** Ticks until Condition holds, at most Seconds; true if it does. */
		bool Until(const TFunctionRef<bool()> Condition, const float Seconds) const
		{
			for (float Time = 0.f; Time < Seconds && !Condition(); Time += 1.f / 60.f)
			{
				F.Tick(1.f / 60.f);
			}
			return Condition();
		}
	};
}

#endif
