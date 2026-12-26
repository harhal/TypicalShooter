// The beam's look (Docs/Features/HackerBody.md R15): with a material of its own it is drawn with that material as it is, without
// one it stays the tinted grey box bar; the hacker's beam has its own material, the buffer's does not.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyLookSettings.h"
#include "Enemies/Types/EnemyShape.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"

namespace EnemiesTypesBeamTest
{
	/** An actor with a telegraph. */
	AActor* SpawnOwner(const ShootingTest::FWorldFixture& F)
	{
		AActor* Owner = F.World->SpawnActor<AActor>();
		USceneComponent* Root = NewObject<USceneComponent>(Owner);
		Owner->SetRootComponent(Root);
		Root->RegisterComponent();
		NewObject<UEnemyTelegraphComponent>(Owner)->RegisterComponent();
		return Owner;
	}

	/** The material the beam is drawn with when the component's own one is Material. */
	UMaterialInterface* GetDrawn(const ShootingTest::FWorldFixture& F, UMaterialInterface* Material)
	{
		AActor* Owner = SpawnOwner(F);
		UEnemyBeamComponent* Beam = NewObject<UEnemyBeamComponent>(Owner);
		Beam->Material = Material;
		Beam->RegisterComponent();
		return Beam->GetBeamMesh() ? Beam->GetBeamMesh()->GetMaterial(0) : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBeamMaterialTest, "TypicalShooter.Enemies.Types.Beam.Material", ShootingTest::Flags)
bool FEnemiesTypesBeamMaterialTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	UMaterialInterface* Own = UMaterial::GetDefaultMaterial(MD_Surface);
	TestTrue(TEXT("Drawn with its own material as it is"), EnemiesTypesBeamTest::GetDrawn(F, Own) == Own);
	const UMaterialInstanceDynamic* Bar = Cast<UMaterialInstanceDynamic>(EnemiesTypesBeamTest::GetDrawn(F, nullptr));
	TestTrue(TEXT("Without one: the tinted grey box bar"), Bar && Bar->Parent == EnemyShape::LoadMaterial());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBeamShapeTest, "TypicalShooter.Enemies.Types.Beam.Shape", ShootingTest::Flags)
bool FEnemiesTypesBeamShapeTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AActor* Owner = EnemiesTypesBeamTest::SpawnOwner(F);
	AActor* Target = EnemiesTypesBeamTest::SpawnOwner(F);
	Target->SetActorLocation(FVector(300.f, 400.f, 0.f));
	UEnemyBeamComponent* Beam = NewObject<UEnemyBeamComponent>(Owner);
	Beam->Shape = EEnemyLookShape::Cylinder;
	Beam->Width = 20.f;
	Beam->RegisterComponent();
	Owner->FindComponentByClass<UEnemyTelegraphComponent>()->Start(EEnemyTelegraphKind::Channel, 5.f, FVector::ZeroVector, Target);
	const UStaticMeshComponent* Mesh = Beam->GetBeamMesh();
	TestTrue(TEXT("Drawn with the chosen shape"), Mesh->GetStaticMesh() == GetDefault<UEnemyLookSettings>()->ShapeMeshes[EEnemyLookShape::Cylinder].Get());
	TestTrue(TEXT("Its axis runs to the target"), Mesh->GetUpVector().Equals(FVector(0.6f, 0.8f, 0.f), 0.01f));
	const FVector Size = Mesh->GetStaticMesh()->GetBoundingBox().GetSize() * Mesh->GetComponentScale();
	TestTrue(TEXT("As long as the way, as thick as Width"), Size.Equals(FVector(20.f, 20.f, 500.f), 0.5f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBeamContentTest, "TypicalShooter.Enemies.Types.Beam.Content", ShootingTest::Flags)
bool FEnemiesTypesBeamContentTest::RunTest(const FString& Parameters)
{
	const AEnemyHacker* Hacker = GetDefault<AEnemyHacker>(EnemyTypesTestContent::LoadTypeClass(TEXT("Hacker")));
	const AEnemyBuffer* Buffer = GetDefault<AEnemyBuffer>(EnemyTypesTestContent::LoadTypeClass(TEXT("Buffer")));
	TestTrue(TEXT("The hacker's beam is made of signs"), Hacker->GetBeam()->Material != nullptr);
	TestTrue(TEXT("The buffer's beam stays a bar"), Buffer->GetBeam()->Material == nullptr);
	return true;
}

#endif
