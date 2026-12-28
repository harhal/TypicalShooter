// Tests of the centaur's rocket storm as authored (BossCentaur R8, R24, R25): circles where the players stand, time to leave them, no
// hurt behind a pillar, a player with full health lives, nothing falls once the boss is dead.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRocketsAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyRocket.h"
#include "EngineUtils.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsStandTest, "TypicalShooter.Enemies.Centaur.Rockets.HurtWhoStands", ShootingTest::Flags)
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
	const TArray<const AEnemyRocket*> First = FindRockets(F);
	if (TestTrue(TEXT("The first rocket is on its way"), First.Num() > 0))
	{
		TestTrue(TEXT("... to where the player stands"), FVector::Dist2D(First[0]->GetActorLocation(), Storm.Player->GetActorLocation()) < 5.0);
		TestTrue(TEXT("... on the floor"), FMath::Abs(First[0]->GetActorLocation().Z) < 5.0);
		TestTrue(TEXT("There is time to run out of the circle"), First[0]->FlightTime * 500.f > First[0]->BlastRadius * 2.f);
	}
	TestEqual(TEXT("No harm before it lands"), Storm.Lost(), 0.f);
	F.Tick(Storm.Rockets->VolleyTime + 3.f);
	TestTrue(FString::Printf(TEXT("Who stands still is hurt (%.0f) and lives"), Storm.Lost()), Storm.Lost() > 0.f && Storm.Lost() < 100.f);
	TestEqual(TEXT("All of them landed"), FindRockets(F).Num(), 0);
	TestEqual(TEXT("On guard again"), Storm.Boss->GetBucketPosition(), EEnemyCentaurBucket::Guard);
	TestEqual(TEXT("The boss did not hurt itself"), Storm.Boss->GetHealth()->GetHealth(), Storm.Boss->GetHealth()->GetMaxHealth());

	// However the rest fall, standing still does not kill.
	const AEnemyRocket* Rocket = Storm.Rockets->RocketClass->GetDefaultObject<AEnemyRocket>();
	const float Share = FMath::Lerp(1.f, Rocket->BlastEdgeShare, FMath::Min(1.f, Storm.Rockets->MinSpread / Rocket->BlastRadius));
	TestTrue(TEXT("The worst volley leaves a player with full health alive"), Rocket->BlastDamage * (1.f + Share * (Storm.Rockets->RocketsPerPlayer - 1)) < 100.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsRunTest, "TypicalShooter.Enemies.Centaur.Rockets.MissWhoLeavesTheCircle", ShootingTest::Flags)
bool FEnemiesCentaurRocketsRunTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	const ShootingTest::FWorldFixture F(true);
	const FStorm Storm(F);
	if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets))
	{
		return false;
	}
	AEnemyRocket* Rocket = AEnemyRocket::Launch(Storm.Rockets->RocketClass, *Storm.Boss, Storm.Boss->GetActorLocation(), FVector(1500.0, 0.0, 0.0));
	F.Tick(Rocket->FlightTime * 0.5f);
	Storm.Player->SetActorLocation(FVector(1500.0, Rocket->BlastRadius + 150.0, 100.0));
	F.Tick(Rocket->FlightTime);
	TestEqual(TEXT("The circle does not follow"), Storm.Lost(), 0.f);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRocketsPillarTest, "TypicalShooter.Enemies.Centaur.Rockets.StoppedByAPillar", ShootingTest::Flags)
bool FEnemiesCentaurRocketsPillarTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurRocketsTest;
	for (const bool bPillar : {false, true})
	{
		const ShootingTest::FWorldFixture F(true);
		const FStorm Storm(F);
		if (!TestNotNull(TEXT("The boss has rockets"), Storm.Rockets))
		{
			return false;
		}
		if (bPillar)
		{
			CentaurTest::SpawnCover(F, ELevelCoverKind::Pillar, FVector(1400.0, 0.0, 0.0));
		}
		const AEnemyRocket* Rocket = AEnemyRocket::Launch(Storm.Rockets->RocketClass, *Storm.Boss, Storm.Boss->GetActorLocation(), FVector(1300.0, 0.0, 0.0));
		F.Tick(Rocket->FlightTime + 0.2f);
		TestEqual(bPillar ? TEXT("Hurt behind a pillar") : TEXT("Hurt in the open"), Storm.Lost() > 0.f, !bPillar);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesRocketFlightTest, "TypicalShooter.Enemies.Rocket.Flight", ShootingTest::Flags)
bool FEnemiesRocketFlightTest::RunTest(const FString& Parameters)
{
	const FVector From(0.0, 0.0, 300.0);
	const FVector To(1000.0, 0.0, 0.0);
	TestEqual(TEXT("Starts at the launcher"), EnemyRocketFlight::GetLocation(From, To, 200.f, 0.f), From);
	TestTrue(TEXT("Lands on the spot"), EnemyRocketFlight::GetLocation(From, To, 200.f, 1.f).Equals(To, 0.1));
	TestEqual(TEXT("Halfway the arc is at its top"), EnemyRocketFlight::GetLocation(From, To, 200.f, 0.5f).Z, 350.0, 0.1);
	return true;
}

#endif
