// The imp drone as authored (NeoPlasma R9): killed, its body goes limp without the ball it carried, and the core lies on the floor
// after the body has gone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/Material.h"
#include "Tests/EnemyBodyBlueprint.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace EnemiesImpDroneBlueprintTest
{
	/** The ball in its cage: the only static part with the plasma material of the loose core. */
	UStaticMeshComponent* FindOrb(const AEnemyCharacter& Drone)
	{
		const UMaterial* Plasma = NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->GetBall()->GetMaterial(0)->GetBaseMaterial();
		TInlineComponentArray<UStaticMeshComponent*> Parts(&Drone);
		UStaticMeshComponent** Orb = Parts.FindByPredicate([Plasma](const UStaticMeshComponent* Part)
		{
			UMaterialInterface* Material = Part->GetMaterial(0);
			return Material && Material->GetBaseMaterial() == Plasma;
		});
		return Orb ? *Orb : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesImpDroneBodyDropsCoreTest, "TypicalShooter.Enemies.ImpDrone.Body.DropsItsCore", ShootingTest::Flags)
bool FEnemiesImpDroneBodyDropsCoreTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Drone = EnemyBodyBlueprint::Spawn(F, EnemyTypesTestContent::ImpDrone);
	Drone->SetActorLocation(FVector(0.0, 0.0, 200.0));
	F.Tick(0.2f);
	const UStaticMeshComponent* Orb = EnemiesImpDroneBlueprintTest::FindOrb(*Drone);
	if (!TestTrue(TEXT("Alive: the ball is in its cage"), Orb && Orb->IsVisible()))
	{
		return false;
	}
	EnemiesTest::Hit(Drone, 1000.f);
	TestFalse(TEXT("Killed: the cage is empty"), Orb->IsVisible());
	const TArray<ANeoPlasmaCore*> Cores = NeoPlasmaTest::FindAll<ANeoPlasmaCore>(F);
	if (!TestEqual(TEXT("... the core is out"), Cores.Num(), 1))
	{
		return false;
	}
	const TWeakObjectPtr<ANeoPlasmaCore> Core = Cores[0];
	const TWeakObjectPtr<AEnemyCharacter> Body = Drone;
	F.Tick(2.f);
	TestTrue(TEXT("The body lies limp"), Body.IsValid() && Body->GetDeathRagdoll()->IsRagdolling() && Body->GetMesh()->GetBoneLocation(TEXT("body")).Z < 100.0);
	F.Tick(Body.IsValid() ? Body->DeathLifeSpan : 0.f);
	TestFalse(TEXT("The body goes away"), Body.IsValid());
	TestTrue(TEXT("The core lies on the floor"), Core.IsValid() && Core->GetActorLocation().Z > 0.0 && Core->GetActorLocation().Z < 60.0);
	return true;
}

#endif
