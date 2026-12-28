// Tests of what the centaur does by itself, by its own behaviour tree (BossCentaur R2, R7-R9, R24).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurUsesEveryAttackTest, "TypicalShooter.Enemies.Centaur.Behavior.UsesEveryAttack", ShootingTest::Flags)
bool FEnemiesCentaurUsesEveryAttackTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	ACharacter* Player = CentaurTest::SpawnPlayer(F, FVector(900.0, 0.0, 0.0));
	USimpleDamageReceiverComponent* Receiver = NewObject<USimpleDamageReceiverComponent>(Player);
	Receiver->MaxDurability = 1000.f;
	Receiver->RegisterComponent();
	bool bRammed = false;
	bool bFired = false;
	bool bSlammed = false;
	bool bGuardedBetween = true;
	for (float Time = 0.f; Time < 60.f && !(bRammed && bFired && bSlammed); Time += 0.1f)
	{
		const bool bRams = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Ram);
		const bool bFires = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Rockets);
		const bool bSlams = Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Slam);
		bGuardedBetween &= bFires || bSlams || Boss->IsStaggered() || Boss->GetBucketPosition() == EEnemyCentaurBucket::Guard;
		bRammed |= bRams;
		bFired |= bFires;
		bSlammed |= bSlams;
		F.Tick(0.1f);
	}
	TestTrue(TEXT("It rammed the far player"), bRammed);
	TestTrue(TEXT("It fired rockets"), bFired);
	TestTrue(TEXT("It walked up and slammed"), bSlammed);
	TestTrue(TEXT("Otherwise the bucket is on guard"), bGuardedBetween);
	F.Tick(3.f);
	TestTrue(TEXT("The player who stood there is hurt"), Receiver->GetDurability() < Receiver->MaxDurability);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurHoldsGroundTest, "TypicalShooter.Enemies.Centaur.Behavior.WalksUpAndHoldsItsGround", ShootingTest::Flags)
bool FEnemiesCentaurHoldsGroundTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	// Only its walk.
	for (const TSubclassOf<UEnemyAbility>& Ability : Boss->GetAbilities()->Abilities)
	{
		Boss->GetAbilitySystemComponent()->ClearAbility(Boss->GetAbilitySystemComponent()->FindAbilitySpecFromClass(Ability)->Handle);
	}
	ACharacter* Player = CentaurTest::SpawnPlayer(F, FVector(1500.0, 0.0, 0.0));
	const auto Distance = [Boss, Player]() { return FVector::Dist2D(Boss->GetActorLocation(), Player->GetActorLocation()); };
	F.Tick(8.f);
	TestTrue(FString::Printf(TEXT("It came to a middle distance (%.0f)"), Distance()), Distance() > 400.0 && Distance() < 900.0);
	const TArray<FName> States = CastChecked<AEnemyAIController>(Boss->GetController())->GetActiveStateNames();
	TestFalse(TEXT("By a tree of its own, without the roles of the others"), States.Contains(FName(TEXT("Combat"))));
	const FVector Stood = Boss->GetActorLocation();
	Player->SetActorLocation(Stood + FVector(300.0, 0.0, -90.0));
	F.Tick(3.f);
	TestTrue(TEXT("It does not back off from who comes near"), FVector::Dist2D(Boss->GetActorLocation(), Stood) < 60.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurNobodyLeftTest, "TypicalShooter.Enemies.Centaur.Behavior.StopsWhenNobodyLives", ShootingTest::Flags)
bool FEnemiesCentaurNobodyLeftTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	ACharacter* First = CentaurTest::SpawnPlayer(F, FVector(1000.0, 0.0, 0.0));
	ACharacter* Second = CentaurTest::SpawnPlayer(F, FVector(1600.0, 0.0, 0.0));
	const AEnemyAIController* Controller = CastChecked<AEnemyAIController>(Boss->GetController());
	const auto IsAttacking = [Boss]()
	{
		return Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Ram) || Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Rockets)
			|| Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Slam);
	};
	F.Tick(0.3f);
	TestTrue(TEXT("The nearest"), Controller->GetTarget() == First);
	CentaurTest::Kill(*First);
	F.Tick(0.3f);
	TestTrue(TEXT("The nearest who lives"), Controller->GetTarget() == Second);
	CentaurTest::Kill(*Second);
	F.Tick(8.f); // what it began ends
	TestNull(TEXT("No target"), Controller->GetTarget());
	bool bAttacked = false;
	for (float Time = 0.f; Time < 15.f; Time += 0.1f)
	{
		F.Tick(0.1f);
		bAttacked |= IsAttacking();
	}
	TestFalse(TEXT("No attack any more"), bAttacked);
	TestEqual(TEXT("The bucket is on guard"), Boss->GetBucketPosition(), EEnemyCentaurBucket::Guard);
	return true;
}

#endif
