// Generates a layered level (LevelRooms) from a biome and builds it in the world: static pieces on every machine, doors,
// elevator exits and (server) the gameplay actors; using an exit rebuilds in place with the next level's parameters.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelParams.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Rooms/LevelRoomsParams.h"
#include "LevelRoomsBuilder.generated.h"

class ALevelDoor;
class ALevelExit;
class ULevelBiome;

UCLASS()
class TYPICALSHOOTER_API ALevelRoomsBuilder : public AActor
{
	GENERATED_BODY()

public:
	/** Tag on spawned static pieces. */
	static const FName PieceTag;

	ALevelRoomsBuilder();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TObjectPtr<const ULevelBiome> Biome;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	FLevelRoomsParams Rooms;

	/** Seed of the first level; 0 = random. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	int32 Seed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	bool bGenerateOnBeginPlay = true;

	/** Where the exits may lead: each exit takes one, different ones while there are enough; empty = this biome and rooms. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Level Generation")
	TArray<FLevelParams> NextLevelOptions;

	/** Server: generates a layout with InSeed (0 = random), builds it and moves the players to the entrance. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	bool GenerateAndBuild(int32 InSeed);

	/** Destroys everything the last build spawned. */
	UFUNCTION(BlueprintCallable, Category = "Level Generation")
	void Clear();

	/** Floor centre of the entrance elevator. */
	UFUNCTION(BlueprintPure, Category = "Level Generation")
	FVector GetEntranceLocation() const;

	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetLevelNumber() const { return LevelNumber; }

	UFUNCTION(BlueprintPure, Category = "Level Generation")
	int32 GetRunSeed() const { return RunSeed; }

	/** Client: generates the layout of Info and builds its static pieces; a build number already applied is ignored. */
	void ApplyBuildInfo(const FLevelBuildInfo& Info);
	const FLevelBuildInfo& GetBuildInfo() const { return BuildInfo; }

	const FLevelRoomLayout& GetLayout() const { return Layout; }
	const FLevelRoomGeometry& GetGeometry() const { return Geometry; }
	const TArray<TObjectPtr<AActor>>& GetPieces() const { return Pieces; }
	/** Server: a door actor per layout door (nullptr for stairs), by layout door index. */
	const TArray<TObjectPtr<ALevelDoor>>& GetDoors() const { return Doors; }
	/** Server: the main exit first. */
	const TArray<TObjectPtr<ALevelExit>>& GetExits() const { return Exits; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BuildPieces(const FLevelRoomLayout& Built);
	AActor* SpawnPiece(const TSoftClassPtr<AActor>& Prefab, const FTransform& Transform);
	FTransform GetPieceTransform(const struct FLevelRoomPiece& Piece) const;
	void SetUpDoors();
	/** An exit in the main exit elevator, open from the start (R6, R11). */
	void SetUpExits();
	ALevelExit* SpawnExit(int32 Elevator, const FLevelParams& Params);
	TArray<FLevelParams> GetShuffledOptions() const;
	void MovePlayersToEntrance() const;
	void OnExitUsed(const ALevelExit* Exit);
	void TravelThroughPendingExit();

	UFUNCTION()
	void OnRep_BuildInfo();

	UPROPERTY(ReplicatedUsing = OnRep_BuildInfo)
	FLevelBuildInfo BuildInfo;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> Pieces;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelDoor>> Doors;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelExit>> Exits;

	FLevelRoomLayout Layout;
	FLevelRoomGeometry Geometry;
	int32 AppliedBuildNumber = 0;
	int32 RunSeed = 0;
	int32 LevelNumber = 0;
	int32 PendingExit = INDEX_NONE;

	/** An exit stands this far inside its elevator from the wall it covers. */
	static constexpr float ExitInset = 20.f;
};
