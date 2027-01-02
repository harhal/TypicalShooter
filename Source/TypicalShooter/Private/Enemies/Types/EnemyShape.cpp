#include "Enemies/Types/EnemyShape.h"

#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyLookSettings.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/LevelThemeSettings.h"
#include "Materials/MaterialInstanceDynamic.h"

UMaterialInterface* EnemyShape::LoadMaterial()
{
	return GetDefault<UEnemyLookSettings>()->Material.LoadSynchronous();
}

UStaticMeshComponent* EnemyShape::Make(AActor& Owner, const EEnemyLookShape Shape, USceneComponent* Parent)
{
	const TSoftObjectPtr<UStaticMesh>* Mesh = GetDefault<UEnemyLookSettings>()->ShapeMeshes.Find(Shape);
	UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(&Owner);
	// Before the mesh: with it an unregistered piece enters the navmesh and is never taken out, a hole under the enemy.
	Piece->SetCanEverAffectNavigation(false);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetGenerateOverlapEvents(false);
	Piece->SetStaticMesh(Mesh ? Mesh->LoadSynchronous() : nullptr);
	Piece->SetupAttachment(Parent);
	return Piece;
}

FVector EnemyShape::GetScale(const UStaticMeshComponent& Piece, const FVector& Size)
{
	const UStaticMesh* Mesh = Piece.GetStaticMesh();
	const FVector MeshSize = Mesh ? Mesh->GetBoundingBox().GetSize() : FVector::ZeroVector;
	return MeshSize.GetMin() > UE_KINDA_SMALL_NUMBER ? Size / MeshSize : FVector::OneVector;
}

UMaterialInstanceDynamic* EnemyShape::CreateMaterial(UStaticMeshComponent& Piece)
{
	UMaterialInterface* Material = LoadMaterial();
	return Material ? Piece.CreateDynamicMaterialInstance(0, Material) : nullptr;
}

void EnemyShape::Paint(UMaterialInstanceDynamic* Material, const FLinearColor& Color, const float Glow)
{
	if (Material)
	{
		Material->SetVectorParameterValue(ULevelThemeSettings::Get().AccentParameter, Color);
		Material->SetVectorParameterValue(ULevelThemeSettings::Get().EmissiveParameter, Color * Glow);
	}
}
