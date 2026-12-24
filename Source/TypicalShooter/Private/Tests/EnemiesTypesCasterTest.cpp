// Tests for the caster (enemy tactics R19): with the token and the player in sight it marks the floor under the player
// (telegraphed, MarkDelay), then the mark burns for ZoneTime hurting whoever stands in it (not the enemies); the mark does
// not follow the player, a stop during the mark removes it, and casts are CastCooldown apart.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "GameFramework/Character.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesCasterTest
{
	struct FScene
	{
		AEnemyCaster* Caster = nullptr;
		ACharacter* Target = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Caster = F.World->SpawnActor<ATestEnemyCaster>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Target = F.World->SpawnActor<ACharacter>(FVector(800.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
			Receiver->MaxDurability = 100.f;
			Receiver->RegisterComponent();
			F.Tick(0.3f);
		}

		float TargetLost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }

		AEnemyHazardZone* Zone() const { return Caster->GetPendingZone(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterDefaultsTest, "TypicalShooter.Enemies.Types.Caster.Defaults", ShootingTest::Flags)
bool FEnemiesTypesCasterDefaultsTest::RunTest(const FString& Parameters)
{
	const AEnemyCaster* Caster = GetDefault<ATestEnemyCaster>();
	TestTrue(TEXT("No gun"), Caster->AttackAbility == nullptr);
	TestNotNull(TEXT("A telegraph"), Caster->GetTelegraph());
	TestNotNull(TEXT("A head"), Caster->GetHeadWeakSpot());
	TestTrue(TEXT("Mid range"), Caster->CastRange >= 1000.f);
	TestTrue(TEXT("Time to step out"), Caster->MarkDelay >= 0.5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterBurnTest, "TypicalShooter.Enemies.Types.Caster.MarkAndBurn", ShootingTest::Flags)
bool FEnemiesTypesCasterBurnTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesCasterTest::FScene S(F);
	AEnemyCharacter* Ally = EnemiesTest::SpawnEnemy(F, FVector(800.f, 80.f, 0.f)); // next to the player, in the mark
	F.Tick(0.2f);
	TestTrue(TEXT("In sight and range"), S.Caster->CanAttack(S.Target));
	S.Caster->UpdateAttack(S.Target, true);
	TestTrue(TEXT("Telegraphed"), S.Caster->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Mark);
	const TWeakObjectPtr<AEnemyHazardZone> Zone = S.Zone();
	if (!TestTrue(TEXT("A mark on the floor"), Zone.IsValid()))
	{
		return false;
	}
	TestTrue(TEXT("Under the player"), FVector::Dist2D(Zone->GetActorLocation(), S.Target->GetActorLocation()) < 10.f);
	TestTrue(TEXT("On the floor"), FMath::Abs(Zone->GetActorLocation().Z) < 5.f);
	TestFalse(TEXT("Not burning yet"), Zone->IsBurning());
	F.Tick(S.Caster->MarkDelay * 0.8f);
	TestEqual(TEXT("No damage during the mark"), S.TargetLost(), 0.f, 0.01f);
	F.Tick(S.Caster->MarkDelay * 0.2f + 0.05f);
	TestTrue(TEXT("Burning"), Zone.IsValid() && Zone->IsBurning());
	F.Tick(1.f);
	const float PerSecond = S.Caster->ZoneDamagePerSecond;
	TestTrue(TEXT("Hurts the player standing in it, about DPS per second"),
		S.TargetLost() >= 0.7f * PerSecond && S.TargetLost() <= 1.4f * PerSecond);
	TestEqual(TEXT("Not the enemies"), Ally->GetHealth()->GetHealth(), Ally->GetHealth()->GetMaxHealth());
	F.Tick(S.Caster->ZoneTime);
	TestFalse(TEXT("Burnt out"), Zone.IsValid());
	const float Lost = S.TargetLost();
	F.Tick(1.f);
	TestEqual(TEXT("No more damage"), S.TargetLost(), Lost, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterStepOutTest, "TypicalShooter.Enemies.Types.Caster.StepOut", ShootingTest::Flags)
bool FEnemiesTypesCasterStepOutTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesCasterTest::FScene S(F);
	S.Caster->UpdateAttack(S.Target, true);
	const TWeakObjectPtr<AEnemyHazardZone> Zone = S.Zone();
	const FVector Marked = Zone.IsValid() ? Zone->GetActorLocation() : FVector::ZeroVector;
	S.Target->SetActorLocation(S.Target->GetActorLocation() + FVector(0.f, S.Caster->ZoneRadius + 200.f, 0.f));
	F.Tick(S.Caster->MarkDelay + 1.f);
	TestTrue(TEXT("The mark stayed where it was put"), Zone.IsValid() && FVector::Dist(Zone->GetActorLocation(), Marked) < 1.f);
	TestEqual(TEXT("Stepped out: unhurt"), S.TargetLost(), 0.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterStopTest, "TypicalShooter.Enemies.Types.Caster.StopAndCooldown", ShootingTest::Flags)
bool FEnemiesTypesCasterStopTest::RunTest(const FString& Parameters)
{
	{
		const ShootingTest::FWorldFixture F(true);
		const EnemiesTypesCasterTest::FScene S(F);
		S.Caster->UpdateAttack(S.Target, false);
		TestNull(TEXT("No token: no mark"), S.Zone());
		S.Caster->UpdateAttack(S.Target, true);
		const TWeakObjectPtr<AEnemyHazardZone> Zone = S.Zone();
		F.Tick(S.Caster->MarkDelay * 0.5f);
		S.Caster->StopAttack(); // staggered
		TestFalse(TEXT("No sign"), S.Caster->GetTelegraph()->IsTelegraphing());
		F.Tick(0.1f);
		TestFalse(TEXT("The mark is gone"), Zone.IsValid());
		F.Tick(S.Caster->MarkDelay + 1.f);
		TestEqual(TEXT("Nothing burnt"), S.TargetLost(), 0.f, 0.01f);
	}
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesCasterTest::FScene S(F);
	S.Caster->UpdateAttack(S.Target, true);
	F.Tick(S.Caster->MarkDelay + 0.1f);
	S.Caster->UpdateAttack(S.Target, true);
	TestFalse(TEXT("Cooling down: no new mark"), S.Caster->GetTelegraph()->IsTelegraphing());
	F.Tick(S.Caster->CastCooldown);
	S.Caster->UpdateAttack(S.Target, true);
	TestTrue(TEXT("Then casts again"), S.Caster->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Mark);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesCasterSightTest, "TypicalShooter.Enemies.Types.Caster.NeedsSight", ShootingTest::Flags)
bool FEnemiesTypesCasterSightTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesCasterTest::FScene S(F);
	AActor* Wall = F.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
	Box->SetBoxExtent(FVector(20.f, 300.f, 400.f));
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Wall->SetRootComponent(Box);
	Box->RegisterComponent();
	Box->SetWorldLocation(FVector(400.f, 0.f, 400.f));
	TestFalse(TEXT("A wall between: no cast"), S.Caster->CanAttack(S.Target));
	S.Caster->UpdateAttack(S.Target, true);
	TestNull(TEXT("No mark"), S.Zone());
	return true;
}

#endif
