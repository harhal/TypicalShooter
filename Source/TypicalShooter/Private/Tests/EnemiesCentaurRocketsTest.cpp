// Tests of the centaur's rocket storm as authored (BossCentaur R8, R24, R25): a hexagon marked at once around the target, which stays
// where it is; there is time to run out of it, who stays is hurt but lives; no hurt behind a wall, nothing falls once the boss
// is dead.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRocketsAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyRocket.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

namespace EnemiesCentaurRocketsTest
{
	struct FStorm
	{
		AEnemyCentaur* Boss = nullptr;
		UEnemyRocketsAbility* Rockets = nullptr;
		ACharacter* Player = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FStorm(const ShootingTest::FWorldFixture& F)
		{
			Boss = CentaurTest::Spawn(F, false);
			Rockets = Boss ? Cast<UEnemyRocketsAbility>(Boss->GetAbilities()->Find(EnemyTags::Ability_Rockets)) : nullptr;
			Player = CentaurTest::SpawnPlayer(F, FVector(1500.0, 0.0, 0.0));
			Receiver = NewObject<USimpleDamageReceiverComponent>(Player);
			Receiver->MaxDurability = 1000.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f);
		}

		bool Use() const { return Boss->GetAbilities()->Use(EnemyTags::Ability_Rockets, Player); }
		float Lost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }
	};

	TArray<const AEnemyRocket*> FindRockets(const ShootingTest::FWorldFixture& F)
	{
		TArray<const AEnemyRocket*> Rockets;
		for (TActorIterator<AEnemyRocket> It(F.World); It; ++It)
		{
			Rockets.Add(*It);
		}
		return Rockets;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsStandTest, "TypicalShooter.Enemies.Centaur.Rockets.HurtWhoStays", ShootingTest::Flags)
bool FEnemiesCentaurRocketsStandTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	const ShootingTest::FWorldFixture F(true);
	const FStorm Storm(F);
	if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets))
	{
		return false;
	}
	TestTrue(TEXT("Used against a far player"), Storm.Use());
	F.Tick(Storm.Rockets->WindUpTime + 0.1f);
	TestEqual(TEXT("The bucket is down"), Storm.Boss->GetBucketPosition(), EEnemyCentaurBucket::Floor);
	const TArray<const AEnemyRocket*> Marked = FindRockets(F);
	TestEqual(TEXT("The whole zone is marked at once"), Marked.Num(), EnemyRocketZone::MakeSpots(Storm.Rockets->ZoneRings, Storm.Rockets->CellRadius).Num());
	TestTrue(TEXT("Its middle is where the player stands"), Marked.ContainsByPredicate([&Storm](const AEnemyRocket* Rocket)
	{
		return FVector::Dist2D(Rocket->GetActorLocation(), Storm.Player->GetActorLocation()) < 5.0 && FMath::Abs(Rocket->GetActorLocation().Z) < 5.0;
	}));
	F.Tick(Storm.Rockets->LandingDelay - 0.3f);
	TestEqual(TEXT("No harm before they land"), Storm.Lost(), 0.f);
	F.Tick(Storm.Rockets->LandingSpread + Storm.Rockets->RecoverTime + 0.5f);
	TestTrue(FString::Printf(TEXT("Who stays is hurt (%.0f) and lives"), Storm.Lost()), Storm.Lost() > 0.f && Storm.Lost() < 100.f);
	TestEqual(TEXT("All of them landed"), FindRockets(F).Num(), 0);
	TestEqual(TEXT("On guard again"), Storm.Boss->GetBucketPosition(), EEnemyCentaurBucket::Guard);
	TestEqual(TEXT("The boss did not hurt itself"), Storm.Boss->GetHealth()->GetHealth(), Storm.Boss->GetHealth()->GetMaxHealth());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsRunTest, "TypicalShooter.Enemies.Centaur.Rockets.MissWhoRunsOut", ShootingTest::Flags)
bool FEnemiesCentaurRocketsRunTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	const ShootingTest::FWorldFixture F(true);
	const FStorm Storm(F);
	const ACharacter* Defaults = CentaurTest::GetPlayerDefaults();
	if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets) || !TestNotNull(TEXT("The player's character"), Defaults))
	{
		return false;
	}
	Storm.Use();
	F.Tick(Storm.Rockets->WindUpTime + 0.1f);
	const TArray<const AEnemyRocket*> Marked = FindRockets(F);
	if (!TestTrue(TEXT("The zone is marked"), Marked.Num() > 0))
	{
		return false;
	}
	// The way out of the middle, straight through a side of the hexagon, at a run without the sprint, half a second late.
	const FVector Start = Storm.Player->GetActorLocation();
	const float Way = Defaults->GetCharacterMovement()->MaxWalkSpeed * (Storm.Rockets->LandingDelay - 0.6f);
	Storm.Player->SetActorLocation(Start + FVector(0.0, Way, 0.0));
	F.Tick(Storm.Rockets->LandingDelay + Storm.Rockets->LandingSpread + 0.2f);
	TestEqual(TEXT("All of them landed"), FindRockets(F).Num(), 0);
	TestEqual(TEXT("The zone did not follow the player"), Storm.Lost(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsWallTest, "TypicalShooter.Enemies.Centaur.Rockets.StayInTheArena", ShootingTest::Flags)
bool FEnemiesCentaurRocketsWallTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	const ShootingTest::FWorldFixture F(true);
	const FStorm Storm(F);
	if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets))
	{
		return false;
	}
	EnemiesTest::SpawnFloor(F, FVector(3000.0, 20.0, 600.0))->SetActorLocation(FVector(1500.0, 300.0, 0.0));
	Storm.Use();
	F.Tick(Storm.Rockets->WindUpTime + 0.1f);
	const TArray<const AEnemyRocket*> Marked = FindRockets(F);
	TestTrue(TEXT("The zone is marked"), Marked.Num() > 0);
	TestFalse(TEXT("Not behind the wall"), Marked.ContainsByPredicate([](const AEnemyRocket* Rocket) { return Rocket->GetActorLocation().Y > 280.0; }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsLivingTest, "TypicalShooter.Enemies.Centaur.Rockets.SpareTheDead", ShootingTest::Flags)
bool FEnemiesCentaurRocketsLivingTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	const ShootingTest::FWorldFixture F(true);
	const FStorm Storm(F);
	if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets) || !TestTrue(TEXT("Used"), Storm.Use()))
	{
		return false;
	}
	CentaurTest::Kill(*Storm.Player);
	F.Tick(Storm.Rockets->WindUpTime + 0.1f);
	TestEqual(TEXT("No rocket at a player who died"), FindRockets(F).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsPillarTest, "TypicalShooter.Enemies.Centaur.Rockets.StoppedByAWall", ShootingTest::Flags)
bool FEnemiesCentaurRocketsPillarTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	for (const bool bWall : {false, true})
	{
		const ShootingTest::FWorldFixture F(true);
		const FStorm Storm(F);
		if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets))
		{
			return false;
		}
		// Within the blast, a thin wall half way.
		const float Radius = Storm.Rockets->RocketClass->GetDefaultObject<AEnemyRocket>()->BlastRadius;
		const FVector Stands = Storm.Player->GetActorLocation() * FVector(1.0, 1.0, 0.0);
		if (bWall)
		{
			EnemiesTest::SpawnFloor(F, FVector(10.0, 1000.0, 500.0))->SetActorLocation(Stands - FVector(0.5 * Radius, 0.0, 0.0));
		}
		AEnemyRocket::Launch(Storm.Rockets->RocketClass, *Storm.Boss, Storm.Boss->GetActorLocation(), Stands - FVector(0.8 * Radius, 0.0, 0.0), 0.f, 1.f);
		F.Tick(1.2f);
		TestEqual(bWall ? TEXT("Hurt behind a wall") : TEXT("Hurt in the open"), Storm.Lost() > 0.f, !bWall);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsDeadTest, "TypicalShooter.Enemies.Centaur.Rockets.GoneWithTheBoss", ShootingTest::Flags)
bool FEnemiesCentaurRocketsDeadTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	const ShootingTest::FWorldFixture F(true);
	const FStorm Storm(F);
	if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets))
	{
		return false;
	}
	Storm.Use();
	F.Tick(Storm.Rockets->WindUpTime + 0.3f);
	TestTrue(TEXT("Rockets are in the air"), FindRockets(F).Num() > 0);
	EnemiesTest::Hit(Storm.Boss, Storm.Boss->GetHealth()->GetMaxHealth() * 2.f);
	F.Tick(3.f);
	TestEqual(TEXT("None is left"), FindRockets(F).Num(), 0);
	TestEqual(TEXT("None fell"), Storm.Lost(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRocketFlightTest, "TypicalShooter.Enemies.Rocket.UpAndDown", ShootingTest::Flags)
bool FEnemiesRocketFlightTest::RunTest(const FString& Parameters)
{
	const FEnemyRocketFlight Flight{FVector(0.0, 0.0, 300.0), FVector(1000.0, 0.0, 0.0), 2000.0, 1500.0, 0.5f, 0.4f};
	TestFalse(TEXT("Not seen in the launcher"), Flight.Find(-0.1f, 3.f).IsSet());
	TestEqual(TEXT("Leaves the launcher"), Flight.Find(0.f, 3.f).Get(FVector::ZeroVector), FVector(0.0, 0.0, 300.0));
	TestEqual(TEXT("Straight up"), Flight.Find(0.5f, 2.5f).Get(FVector::ZeroVector), FVector(0.0, 0.0, 2000.0));
	TestFalse(TEXT("Out of sight"), Flight.Find(1.f, 2.f).IsSet());
	TestTrue(TEXT("Falls from above the spot"), Flight.Find(2.6f, 0.4f).Get(FVector::ZeroVector).Equals(FVector(1000.0, 0.0, 1500.0), 0.1));
	TestTrue(TEXT("Lands on it"), Flight.Find(3.f, 0.f).Get(FVector::ZeroVector).Equals(FVector(1000.0, 0.0, 0.0), 0.1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRocketZoneTest, "TypicalShooter.Enemies.Rocket.EvenHexagon", ShootingTest::Flags)
bool FEnemiesRocketZoneTest::RunTest(const FString& Parameters)
{
	const TArray<FVector2D> Spots = EnemyRocketZone::MakeSpots(2, 200.f);
	const double Step = 200.0 * FMath::Sqrt(3.0);
	TestEqual(TEXT("The middle and two rings"), Spots.Num(), 19);
	TestTrue(TEXT("One in the middle"), Spots.Num() > 0 && Spots[0].IsNearlyZero());
	for (const FVector2D& Spot : Spots)
	{
		double Nearest = TNumericLimits<double>::Max();
		for (const FVector2D& Other : Spots)
		{
			Nearest = &Other == &Spot ? Nearest : FMath::Min(Nearest, FVector2D::Distance(Spot, Other));
		}
		TestEqual(TEXT("As far from its neighbour as any"), Nearest, Step, 0.1);
		TestTrue(TEXT("Within the zone"), Spot.Size() <= 2.0 * Step + 0.1);
	}
	return true;
}

#endif
