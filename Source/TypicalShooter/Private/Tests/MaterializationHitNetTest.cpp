// The barrier of an appearing enemy over the network (Docs/Features/Materialization.md R10, R17), Play In Editor on Lvl_TestSandbox as a
// listen server with a client: the client sees the circle, and a shot that does nothing lights the barrier and throws its pieces there.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemComponent.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/MaterializationLook.h"
#include "Tests/NeoPlasmaNetScene.h"

namespace MaterializationHitNetTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;

	struct FStage
	{
		TWeakObjectPtr<AEnemyCharacter> Enemy;
		const float RiseTime = GetDefault<UMaterializationSettings>()->RiseTime;

		void Spawn(const FNetScene& Scene)
		{
			GetMutableDefault<UMaterializationSettings>()->RiseTime = 60.f;
			const FTransform Place(Scene.Server()->GetFirstPlayerController()->GetPawn()->GetActorLocation() + FVector(300.0, 0.0, 50.0));
			Enemy = Scene.Server()->SpawnActorDeferred<AEnemyCharacter>(EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer), Place,
				nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->GetMaterialization()->Appear();
			Enemy->FinishSpawning(Place);
		}

		void Restore() const { GetMutableDefault<UMaterializationSettings>()->RiseTime = RiseTime; }

		/** World's circles whose materials remember a hit: the barrier and the pieces. */
		static int32 CountHit(const UWorld* World)
		{
			int32 Found = 0;
			for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
			{
				const AActor* Circle = MaterializationLook::FindCircle(**It);
				TArray<UMeshComponent*> Parts;
				if (Circle)
				{
					Circle->GetComponents(Parts);
				}
				for (const UMeshComponent* Part : Parts)
				{
					// A: when it was, seconds since the start; long before it while there was none.
					FLinearColor Hit(0.f, 0.f, 0.f, -1.f);
					Found += Part->GetMaterial(0) && Part->GetMaterial(0)->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Hit0")), Hit) && Hit.A >= 0.f ? 1 : 0;
				}
			}
			return Found;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationHitNetTest, "TypicalShooter.Materialization.EverybodySeesTheBarrierHit", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FMaterializationHitNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	using namespace MaterializationHitNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<FStage> Stage = MakeShared<FStage>();
	WaitUntil(this, Scene, TEXT("An enemy begins a long pass"), 1.0, [Scene, Stage]() { Stage->Spawn(*Scene); return true; });
	WaitUntil(this, Scene, TEXT("Everybody sees its circle"), 10.0, [Scene]()
	{
		return Scene->Everybody([](const UWorld* World)
		{
			const TActorIterator<AEnemyCharacter> It(World);
			return It && It->GetMaterialization()->GetPass() == EMaterializationPass::Appear && MaterializationLook::FindCircle(**It);
		});
	});
	WaitUntil(this, Scene, TEXT("A shot hits it"), 1.0, [this, Stage]()
	{
		const float Before = Stage->Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute());
		EnemiesTest::Shoot(*Stage->Enemy, FVector::BackwardVector, 10.f);
		TestEqual(TEXT("The shot does nothing"), Stage->Enemy->GetAbilitySystemComponent()->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()), Before);
		return true;
	});
	WaitUntil(this, Scene, TEXT("Everybody sees the barrier and the pieces of the shot"), 10.0, [Scene]()
	{
		Scene->Missing = FString::Printf(TEXT("server %d, client %d"), FStage::CountHit(FNetScene::Server()), FStage::CountHit(FNetScene::Clients()[0]));
		return Scene->Everybody([](const UWorld* World) { return FStage::CountHit(World) == 2; });
	});
	Finish(Scene);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Stage]() { Stage->Restore(); return true; }));
	return true;
}

#endif
