// What is attached to an actor goes through the materialization circle with it (Docs/Features/Materialization.md R19): a parasite on a
// neck, also one that took hold in the middle of the pass. What becomes of it when its actor has vanished is not the circle's business.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/MaterializationLook.h"

namespace MaterializationAttachedTest
{
	using namespace MaterializationLook;

	/** A cube on To, as high as its middle; Material: none for one that cannot be cut. */
	AStaticMeshActor* Attach(AActor& To, UMaterialInterface* Material)
	{
		AStaticMeshActor* Thing = To.GetWorld()->SpawnActor<AStaticMeshActor>(To.GetActorLocation(), FRotator::ZeroRotator);
		Thing->SetMobility(EComponentMobility::Movable);
		Thing->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		if (Material)
		{
			Thing->GetStaticMeshComponent()->SetMaterial(0, Material);
		}
		Thing->AttachToActor(&To, FAttachmentTransformRules::KeepWorldTransform);
		return Thing;
	}

	bool IsHologram(const AStaticMeshActor& Thing)
	{
		const UMaterialInterface& Material = *Thing.GetStaticMeshComponent()->GetMaterial(0);
		return ReadScalar(Material, TEXT("MaterializeCut")) == 1.f && ReadScalar(Material, TEXT("MaterializeHologram")) == 1.f;
	}

	bool IsSeen(const AStaticMeshActor& Thing) { return Thing.GetStaticMeshComponent()->IsVisible(); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationAttachedTest, "TypicalShooter.Materialization.AttachedActorsComeAndGoWithIt", ShootingTest::Flags)
bool FMaterializationAttachedTest::RunTest(const FString& Parameters)
{
	using namespace MaterializationAttachedTest;
	const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const FTransform Place(FVector(0.0, 0.0, 100.0));
	AEnemyCharacter* Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer), Place,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Enemy->GetMaterialization()->Appear();
	Enemy->FinishSpawning(Place);
	// The circle has made the enemy's own copy of it: the parasite gets the original.
	const UMaterialInstanceDynamic* Own = Cast<UMaterialInstanceDynamic>(Enemy->GetMesh()->GetMaterial(0));
	UMaterialInterface* Cut = Own ? Own->Parent.Get() : Enemy->GetMesh()->GetMaterial(0);
	AStaticMeshActor* Parasite = Attach(*Enemy, Cut);
	AStaticMeshActor* OnParasite = Attach(*Parasite, nullptr);
	F.Tick(0.5f * Times.DrawTime);
	TestTrue(TEXT("What is attached is a hologram, too"), IsHologram(*Parasite));
	TestFalse(TEXT("What is attached to that and cannot be cut waits"), IsSeen(*OnParasite));
	AStaticMeshActor* Late = Attach(*Enemy, nullptr);
	F.Tick(0.1f);
	TestFalse(TEXT("One that took hold in the middle of the pass waits"), IsSeen(*Late));
	F.Tick(Times.GetPassTime());
	TestFalse(TEXT("Nothing cuts them after the pass"), IsHologram(*Parasite));
	TestTrue(TEXT("All are there"), IsSeen(*OnParasite) && IsSeen(*Late));

	const TWeakObjectPtr<AEnemyCharacter> Gone = Enemy;
	Enemy->GetMaterialization()->Vanish();
	F.Tick(Times.GetBodyTime() + 0.1f);
	TestTrue(TEXT("They vanish with it"), IsHologram(*Parasite) && !IsSeen(*OnParasite) && !IsSeen(*Late));
	F.Tick(Times.FadeTime + 0.1f);
	TestFalse(TEXT("The actor is removed"), Gone.IsValid());
	TestTrue(TEXT("What was attached is left to its own owner"), IsValid(Parasite) && !Parasite->GetAttachParentActor() && IsValid(Late));
	TestTrue(TEXT("... with what is attached to it"), OnParasite->GetAttachParentActor() == Parasite);
	return true;
}

#endif
