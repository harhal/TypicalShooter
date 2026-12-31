// Tests of what the centaur does by itself, by its own behaviour tree (BossCentaur R2, R7-R9, R24).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurKeepsFacingTest, "TypicalShooter.Enemies.Centaur.Behavior.TurnsOnlyInWindUps", ShootingTest::Flags)
bool FEnemiesCentaurKeepsFacingTest::RunTest(const FString& Parameters)
{
	// Who is in front of it when the attack begins and then runs round it: followed while the sign of the attack is shown, no longer.
	for (const TPair<FGameplayTag, double>& Attack : TArray<TPair<FGameplayTag, double>>{{EnemyTags::Ability_Slam, 380.0},
		{EnemyTags::Ability_Rockets, 900.0}, {EnemyTags::Ability_Ram, 1200.0}})
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
		if (!TestNotNull(TEXT("The boss"), Boss))
		{
			return false;
		}
		const FString What = Attack.Key.ToString();
		ACharacter* Player = CentaurTest::SpawnPlayer(F, FVector(Attack.Value, 0.0, 0.0));
		const auto IsUsing = [Boss, &Attack]() { return Boss->GetAbilities()->IsUsing(Attack.Key); };
		for (const TSubclassOf<UEnemyAbility>& Ability : Boss->GetAbilities()->Abilities)
		{
			const FGameplayAbilitySpec* Spec = Boss->GetAbilitySystemComponent()->FindAbilitySpecFromClass(Ability);
			if (Spec && !Ability.GetDefaultObject()->GetAssetTags().HasTag(Attack.Key))
			{
				Boss->GetAbilitySystemComponent()->ClearAbility(Spec->Handle);
			}
		}
		for (float Time = 0.f; Time < 5.f && !IsUsing(); Time += 0.05f)
		{
			F.Tick(0.05f);
		}
		if (!TestTrue(What + TEXT(" begins"), IsUsing()))
		{
			continue;
		}
		Player->SetActorLocation(Boss->GetActorLocation() + FVector(0.0, 900.0, -90.0));
		double Aimed = 0.0;
		double Turned = 0.0;
		for (float Time = 0.f; Time < 10.f && IsUsing(); Time += 0.05f)
		{
			const double Yaw = Boss->GetActorRotation().Yaw;
			const bool bSign = Boss->GetTelegraph()->IsTelegraphing();
			F.Tick(0.05f);
			// The steps where the sign goes on or out belong to neither.
			if (IsUsing() && bSign == Boss->GetTelegraph()->IsTelegraphing())
			{
				(bSign ? Aimed : Turned) += FMath::Abs(FRotator::NormalizeAxis(Boss->GetActorRotation().Yaw - Yaw));
			}
		}
		TestTrue(FString::Printf(TEXT("%s: it aims in the wind-up (%.1f)"), *What, Aimed), Aimed > 10.0);
		TestTrue(FString::Printf(TEXT("%s: not after it (%.1f)"), *What, Turned), Turned < 1.0);
		const double Faced = Boss->GetActorRotation().Yaw;
		Player->SetActorLocation(Boss->GetActorLocation() - Boss->GetActorForwardVector() * 900.0 + FVector(0.0, 0.0, -90.0));
		F.Tick(1.f);
		TestTrue(What + TEXT(" over: it turns again"), FMath::Abs(FRotator::NormalizeAxis(Boss->GetActorRotation().Yaw - Faced)) > 10.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurRamKeepsTargetTest, "TypicalShooter.Enemies.Centaur.Behavior.RamKeepsItsTarget", ShootingTest::Flags)
bool FEnemiesCentaurRamKeepsTargetTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, true);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	CentaurTest::SpawnPlayer(F, FVector(1200.0, 0.0, 0.0));
	const auto IsRamming = [Boss]() { return Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Ram); };
	for (float Time = 0.f; Time < 30.f && !IsRamming(); Time += 0.05f)
	{
		F.Tick(0.05f);
	}
	if (!TestTrue(TEXT("It rams the only player"), IsRamming()))
	{
		return false;
	}
	const FVector Began = Boss->GetActorLocation();
	const double Yaw = Boss->GetActorRotation().Yaw;
	const ACharacter* Nearer = CentaurTest::SpawnPlayer(F, FVector(Began.X, Began.Y + 700.0, 0.0));
	F.Tick(0.3f);
	TestTrue(TEXT("Somebody else is the nearest now"), CastChecked<AEnemyAIController>(Boss->GetController())->GetTarget() == Nearer);
	double Turned = 0.0;
	for (float Time = 0.f; Time < 10.f && IsRamming(); Time += 0.05f)
	{
		F.Tick(0.05f);
		Turned = IsRamming() ? FMath::Max(Turned, FMath::Abs(FRotator::NormalizeAxis(Boss->GetActorRotation().Yaw - Yaw))) : Turned;
	}
	TestTrue(FString::Printf(TEXT("It does not turn to who came nearer (%.1f)"), Turned), Turned < 10.0);
	TestTrue(TEXT("It gallops at the first player"), Boss->GetActorLocation().X > Began.X + 300.0);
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
