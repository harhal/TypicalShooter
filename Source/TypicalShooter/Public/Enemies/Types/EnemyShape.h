// Builds the primitive grey box pieces of the enemies (their parts, markers, beams, sparks) out of the meshes and the material
// of UEnemyLookSettings: no collision, tinted through the theme parameters.

#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;
enum class EEnemyLookShape : uint8;

namespace EnemyShape
{
	/** The grey box material; null when the settings have none. */
	UMaterialInterface* LoadMaterial();

	/** An unregistered piece of Shape on Owner: set it up, then register it. */
	UStaticMeshComponent* Make(AActor& Owner, EEnemyLookShape Shape, USceneComponent* Parent);

	/** Relative scale that makes Piece's mesh Size (cm). */
	FVector GetScale(const UStaticMeshComponent& Piece, const FVector& Size);

	/** Gives Piece its own instance of the grey box material (null without one). */
	UMaterialInstanceDynamic* CreateMaterial(UStaticMeshComponent& Piece);

	/** Colour and emissive strength; a null material is ignored. */
	void Paint(UMaterialInstanceDynamic* Material, const FLinearColor& Color, float Glow);
}
