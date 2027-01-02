// The death of every kind of enemy over the network (Docs/Features/DeathEffects.md R1, R3, R11), Play In Editor on Lvl_TestSandbox
// as a listen server with a client: a demon burns away and leaves nothing, a robot falls apart into its pile, nobody ragdolls.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Animation/DeathRagdollComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "EngineUtils.h"
#include "Scrap/ScrapPile.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/NeoPlasmaNetScene.h"

namespace EnemiesDeathFlowTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;

	/** Between the enemies, cm. */
	constexpr double Apart = 220.0;

	struct FCast
	{
		TArray<TWeakObjectPtr<AEnemyCharacter>> Enemies;
		float Scrap = 0.f;
		/** Classes the client saw dead and dying its way. */
		TSet<FString> SeenDying;
		bool bRagdoll = false;
	};

	bool SpawnCast(FNetScene& Scene, FCast& Cast)
	{
		const APawn* Player = Scene.FindCarrier();
		const TArray<UClass*> Types = {LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath), EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer),
			EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::ImpDrone), EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Buffer),
			EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Caster), EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Summoner)};
		if (!Player || Types.Contains(nullptr))
		{
			return false;
		}
		for (int32 Index = 0; Index < Types.Num(); ++Index)
		{
			const double Lift = Types[Index]->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() - Player->GetSimpleCollisionHalfHeight();
			const FVector Place = Player->GetActorLocation() + (300.0 + Apart * (Index / 3)) * Player->GetActorForwardVector()
				+ Apart * (Index % 3 - 1) * Player->GetActorRightVector() + (Lift + 2.0) * FVector::UpVector;
			const FTransform Transform(Place);
			AEnemyCharacter* Enemy = FNetScene::Server()->SpawnActorDeferred<AEnemyCharacter>(Types[Index], Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
			Enemy->FinishSpawning(Transform);
			Cast.Enemies.Add(Enemy);
			Cast.Scrap += Enemy->GetDeath()->Scrap;
		}
		return true;
	}

	/** Every frame on World: who dies there does it its own way. */
	void Watch(FCast& Cast, const UWorld* World)
	{
		for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
		{
			if (!It->IsDead() || !It->GetMesh()->GetSkeletalMeshAsset())
			{
				continue;
			}
			Cast.bRagdoll |= It->GetMesh()->IsAnySimulatingPhysics();
			float Burn = 0.f;
			const bool bBurns = It->GetMesh()->GetMaterial(0)->GetScalarParameterValue(FName(TEXT("Burn")), Burn) && Burn > 0.f;
			const bool bRobot = It->GetDeath()->Composition == EEnemyComposition::Robot;
			if (World->GetNetMode() == NM_Client && bBurns && bRobot == EnemiesDeathPartsTest::ShowsParts(**It))
			{
				Cast.SeenDying.Add(It->GetClass()->GetName());
			}
		}
	}

	/** Scrap in all the piles; piles close by may have run together. */
	float CountScrap(const UWorld* World)
	{
		float Scrap = 0.f;
		for (TActorIterator<AScrapPile> It(World); It; ++It)
		{
			Scrap += It->GetAmount();
		}
		return Scrap;
	}

	/** Bodies of the cast's classes World still has. */
	int32 CountDead(const UWorld* World)
	{
		int32 Count = 0;
		for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
		{
			Count += It->IsDead() ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathFlowTest, "TypicalShooter.Enemies.Death.Flow", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesDeathFlowTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	using namespace EnemiesDeathFlowTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<FCast> Cast = MakeShared<FCast>();
	WaitUntil(this, Scene, TEXT("Robots and demons before the client's player"), 5.0, [Scene, Cast]() { return SpawnCast(*Scene, *Cast); });
	WaitUntil(this, Scene, TEXT("The client sees them"), 10.0, [Cast]()
	{
		int32 Seen = 0;
		for (TActorIterator<AEnemyCharacter> It(FNetScene::Clients()[0]); It; ++It)
		{
			Seen += It->HasActorBegunPlay() ? 1 : 0;
		}
		return Seen >= Cast->Enemies.Num();
	});
	WaitUntil(this, Scene, TEXT("All are killed"), 1.0, [Cast]()
	{
		bool bDead = true;
		for (const TWeakObjectPtr<AEnemyCharacter>& Enemy : Cast->Enemies)
		{
			Enemy->GetHealth()->Lose(Enemy->GetHealth()->GetMaxHealth());
			bDead &= Enemy->IsDead();
		}
		return bDead;
	});
	WaitUntil(this, Scene, TEXT("The client sees each die its own way, then no body and the scrap of every robot"), 15.0, [Scene, Cast]()
	{
		const UWorld* Client = FNetScene::Clients()[0];
		Watch(*Cast, FNetScene::Server());
		Watch(*Cast, Client);
		Scene->Missing = FString::Printf(TEXT("%d seen dying, %d bodies, scrap %.2f and %.2f of %.2f"), Cast->SeenDying.Num(), CountDead(Client), CountScrap(FNetScene::Server()), CountScrap(Client), Cast->Scrap);
		return Cast->SeenDying.Num() == Cast->Enemies.Num() && CountDead(Client) == 0 && CountDead(FNetScene::Server()) == 0
			&& FMath::IsNearlyEqual(CountScrap(FNetScene::Server()), Cast->Scrap, 0.01f) && FMath::IsNearlyEqual(CountScrap(Client), Cast->Scrap, 0.01f);
	});
	WaitUntil(this, Scene, TEXT("Nobody fell as a ragdoll"), 1.0, [Cast]() { return !Cast->bRagdoll; });
	Finish(Scene);
	return true;
}

#endif
