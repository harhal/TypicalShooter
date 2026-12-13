// Shared setup of the run builder tests (bare world): test biomes with plain static mesh pieces, a three-level run and
// a builder spawned with a run or a biome.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/RunDefinition.h"

namespace RunBuildTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	inline ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Piece;
		Biome->Rooms.Ramp = Piece;
		Biome->Rooms.Wall = Piece;
		Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Piece;
		Biome->Rooms.DoorStripe = Piece;
		Biome->Rooms.Chamfer = Piece;
		return Biome;
	}

	inline FRunLevel MakeLevel(const TArray<const ULevelBiome*>& Biomes, const int32 Level)
	{
		FRunLevel Result;
		Result.Level = Level;
		for (const ULevelBiome* Biome : Biomes)
		{
			Result.Biomes.Add({Biome, 1.f});
		}
		return Result;
	}

	/** Level 1: {A} at 5; level 2: {B, C, D} at 20; level 3: {E} at 30. */
	struct FRun
	{
		TArray<const ULevelBiome*> Biomes;
		URunDefinition* Definition = nullptr;

		FRun()
		{
			for (int32 Index = 0; Index < 5; ++Index)
			{
				Biomes.Add(MakeBiome());
			}
			Definition = NewObject<URunDefinition>();
			Definition->Levels = {
				MakeLevel({Biomes[0]}, 5),
				MakeLevel({Biomes[1], Biomes[2], Biomes[3]}, 20),
				MakeLevel({Biomes[4]}, 30)};
		}
	};

	/** Uses the builder's first exit (the main one) and lets the rebuild happen: after its cab's ride. */
	inline void UseFirstExit(ShootingTest::FWorldFixture& Fixture, const ALevelRoomsBuilder& Builder)
	{
		IPlayerInteractive::Execute_Interact(Builder.GetExits()[0], EInteractionType::Open);
		const float Ride = Builder.GetElevatorCabs().Num() > 1 ? Builder.GetElevatorCabs()[1]->GetRideDuration() : 0.f;
		Fixture.Tick(0.05f + Ride + 0.1f);
	}

	inline ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const URunDefinition* Run, const ULevelBiome* Biome, const int32 Seed)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Run = Run;
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}
}

#endif
