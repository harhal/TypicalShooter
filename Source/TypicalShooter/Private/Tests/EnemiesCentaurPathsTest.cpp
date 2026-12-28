// The centaur boss has a navmesh of its own size (BossCentaur R3), in Play In Editor: on a platform with a wall and a gap in it
// the shooter finds a way through a narrow gap, the boss only through a wide one; every other enemy stays on the common mesh.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/PIETestWorld.h"
#include "Tests/TestMaps.h"

namespace EnemiesCentaurPathsTest
{
	constexpr double Timeout = 40.0;
	constexpr double PlatformTop = 600.0;
	constexpr double NarrowGap = 200.0;
	constexpr double WideGap = 450.0;

	void AddBox(UWorld& World, const FVector& Center, const FVector& Size)
	{
		AActor* Actor = World.SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
		Box->SetBoxExtent(Size * 0.5);
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Box->SetCanEverAffectNavigation(true);
		Actor->SetRootComponent(Box);
		Box->SetWorldLocation(Center);
		Box->RegisterComponent();
	}

	/** A platform around (0, Y) with a wall across it and a gap in the wall's middle. */
	void AddPlatform(UWorld& World, const double Y, const double Gap)
	{
		const FVector2D Size(2400.0, 1200.0);
		AddBox(World, FVector(0.0, Y, PlatformTop - 10.0), FVector(Size, 20.0));
		const double Side = (Size.Y - Gap) * 0.5;
		for (const double Sign : {-1.0, 1.0})
		{
			AddBox(World, FVector(0.0, Y + Sign * (Gap + Side) * 0.5, PlatformTop + 200.0), FVector(100.0, Side, 400.0));
		}
	}

	AEnemyCharacter* SpawnFor(UWorld& World, UClass* Class)
	{
		const FTransform Transform(FVector(0.0, 0.0, 3000.0));
		AEnemyCharacter* Enemy = World.SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Enemy->AutoPossessAI = EAutoPossessAI::Disabled;
		Enemy->FinishSpawning(Transform);
		return Enemy;
	}

	const ANavigationData* GetMesh(UWorld& World, const AEnemyCharacter& Enemy)
	{
		return FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World)->GetNavDataForProps(Enemy.GetNavAgentPropertiesRef());
	}

	bool HasWay(UWorld& World, const AEnemyCharacter& Enemy, const double Y)
	{
		const ANavigationData* Mesh = GetMesh(World, Enemy);
		if (!Mesh)
		{
			return false;
		}
		FPathFindingQuery Query(&Enemy, *Mesh, FVector(-900.0, Y, PlatformTop), FVector(900.0, Y, PlatformTop));
		Query.SetAllowPartialPaths(false);
		const FPathFindingResult Result = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World)->FindPathSync(Enemy.GetNavAgentPropertiesRef(), Query);
		return Result.IsSuccessful() && !Result.IsPartial();
	}

	struct FState
	{
		double Started = 0.0;
		TWeakObjectPtr<AEnemyCharacter> Shooter;
		TWeakObjectPtr<AEnemyCharacter> Boss;
	};

	void Check(FAutomationTestBase& Test, UWorld& World, const FState& State)
	{
		Test.TestTrue(TEXT("The shooter gets through the narrow gap"), HasWay(World, *State.Shooter, -700.0));
		Test.TestFalse(TEXT("The boss does not"), HasWay(World, *State.Boss, -700.0));
		Test.TestTrue(TEXT("The boss gets through the wide one"), HasWay(World, *State.Boss, 700.0));
		const ANavigationData* Common = GetMesh(World, *State.Shooter);
		Test.TestTrue(TEXT("The boss has a mesh of its own"), GetMesh(World, *State.Boss) != Common);
		for (const TCHAR* Name : EnemyTypesTestContent::GetTypeNames())
		{
			AEnemyCharacter* Enemy = SpawnFor(World, EnemyTypesTestContent::LoadTypeClass(Name));
			Test.TestTrue(FString::Printf(TEXT("%s walks on the common mesh"), Name), GetMesh(World, *Enemy) == Common);
			Enemy->Destroy();
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurPathsTest, "TypicalShooter.Enemies.Centaur.Paths",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesCentaurPathsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurPathsTest;
	const TSharedRef<FState> State = MakeShared<FState>();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		UWorld* World = PIETestWorld::FindAuthority();
		const double Now = FPlatformTime::Seconds();
		State->Started = State->Started == 0.0 ? Now : State->Started;
		if (Now - State->Started > Timeout)
		{
			AddError(TEXT("The navmesh of the platforms was not built in time."));
			return true;
		}
		if (!World || !World->HasBegunPlay())
		{
			return false;
		}
		if (!State->Boss.IsValid())
		{
			AddPlatform(*World, -700.0, NarrowGap);
			AddPlatform(*World, 700.0, WideGap);
			State->Shooter = SpawnFor(*World, LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath));
			State->Boss = SpawnFor(*World, CentaurTest::LoadBossClass());
			return false;
		}
		// Both meshes are there once each of the two has a way through the wide gap.
		if (!HasWay(*World, *State->Shooter, 700.0) || !HasWay(*World, *State->Boss, 700.0)
			|| FNavigationSystem::GetCurrent<UNavigationSystemV1>(World)->IsNavigationBuildInProgress())
		{
			return false;
		}
		Check(*this, *World, *State);
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
