// Base of the grey box level prefabs: geometry made of engine cubes, rebuilt in OnConstruction.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/GreyBox/LevelKitPart.h"
#include "LevelGreyBox.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API ALevelGreyBox : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelGreyBox();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	TSoftObjectPtr<UStaticMesh> BoxMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grey Box")
	TSoftObjectPtr<UMaterialInterface> Material;

	/** Art kit meshes built after the grey geometry (SlumsBiome R2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Kit")
	TArray<FLevelKitPart> KitParts;

protected:
	/** The context's variant changes the geometry: rebuild (BiomeSettings T2b). */
	virtual void HandleTileContext() override;

	ELevelTileVariant GetVariant() const { return GetTileContext().Variant; }

	/** Removes the built boxes and builds them again (after a property change at runtime). */
	void RebuildGeometry();

	/** Adds the geometry; called on every construction after the previous boxes were removed. */
	virtual void BuildGeometry() {}

	/** Adds a box (local centre, half size, rotation) with Material. */
	UStaticMeshComponent* AddBox(const FVector& Center, const FVector& HalfSize, const FRotator& Rotation = FRotator::ZeroRotator);

	/** Registers a component created in BuildGeometry, so it is removed on the next construction. */
	void AddBuiltComponent(UActorComponent* Component);

private:
	void BuildKitParts();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UActorComponent>> BuiltComponents;
};
