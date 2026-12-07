// Generates a level from a biome and builds it in the world: tile prefabs and edge pieces (LevelGeneration R13).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelLayout.h"
#include "LevelGen/LevelShapeParams.h"
#include "LevelBuilder.generated.h"

class AEnemyWaveSpawner;
class ULevelBiome;
class ULevelEdgeSet;

UCLASS()
class TYPICALSHOOTER_API ALevelBuilder : public AActor
{
	GENERATED_BODY()

public:
	/** Tag on spawned tile prefabs / edge pieces. */
	static const FName TileTag;
	static const FName EdgeTag;

	ALevelBuilder();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TObjectPtr<const ULevelBiome> Biome;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	FLevelShapeParams Shape;

	/** Seed of the first level; 0 = random. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 Seed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	bool bGenerateOnBeginPlay = true;

	/** Generates a layout from Biome and Shape with InSeed (0 = random), builds it and moves the players to the entrance. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	bool GenerateAndBuild(int32 InSeed);

	/** Removes the previous build (and its wave spawner), then spawns every tile prefab and edge piece of Layout (local). */
	void Build(const FLevelLayout& Layout, const ULevelEdgeSet* EdgeSet);

	/** Destroys everything the last Build spawned. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	void Clear();

	/** Floor centre of the entrance tile of the current layout. */
	UFUNCTION(BlueprintPure, Category = "Level Generation")
	FVector GetEntranceLocation() const;

	/** Spawner of the current level's waves (server); nullptr on clients or before a build. */
	UFUNCTION(BlueprintPure, Category = "Level Generation")
	AEnemyWaveSpawner* GetWaveSpawner() const { return WaveSpawner; }

	const FLevelLayout& GetLayout() const { return Layout; }
	const TArray<TObjectPtr<AActor>>& GetBuiltActors() const { return BuiltActors; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	AActor* SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform, FName Tag);
	void MovePlayersToEntrance() const;
	/** Server: a wave spawner playing the biome's waves once, spawning on the layout's spawn tiles. */
	void SetUpWaves();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> BuiltActors;

	UPROPERTY(Transient)
	TObjectPtr<AEnemyWaveSpawner> WaveSpawner;

	FLevelLayout Layout;

	/** Enemies spread over this share of the tile size around a spawn tile's centre. */
	static constexpr float SpawnSpreadShare = 0.25f;
};
