// The cab of an elevator shaft (LevelGenerationRules A2, A3): a hex platform at the floor of the shaft's door layer that
// carries the players in and out of a level. Spawned by the server, replicated.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelElevatorCab.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelElevatorCab : public AActor
{
	GENERATED_BODY()

public:
	ALevelElevatorCab();

	/** Hex tile size of the shaft cell (flat to flat), cm; set by the server before FinishSpawning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Elevator", meta = (ClampMin = 100, Units = "cm"))
	float TileSize = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Elevator")
	TSoftObjectPtr<UMaterialInterface> PlatformMaterial;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostNetReceive() override;

private:
	/** Sizes the platform slabs to the tile; the platform's top is the actor's location. */
	void UpdateLayout();

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TObjectPtr<USceneComponent> Platform;

	UPROPERTY(VisibleAnywhere, Category = "Elevator")
	TArray<TObjectPtr<UStaticMeshComponent>> PlatformParts;

	static constexpr int32 PlatformPartCount = 3;
	static constexpr float PlatformThickness = 20.f;
};
