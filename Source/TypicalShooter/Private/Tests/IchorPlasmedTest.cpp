// Tests of the status "plasmed" (IchorAndBomb R18-R20) as authored: the pool of a NeoPlasma blast gives it to everybody who stands in it but
// the one it spares, it holds a while after that, does not stack, burns the same at every level, past armor, and is seen on the body.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "NeoPlasma/NeoPlasmaSettings.h"
#include "NeoPlasma/NeoPlasmaTags.h"
#include "NeoPlasma/PlasmedEffect.h"
#include "Shooting/HealthComponent.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Tests/NeoPlasmaTestFixture.h"
#include "Tests/TestShooting.h"

namespace IchorPlasmedTest
{
	bool IsPlasmed(const AActor* Actor)
	{
		const UAbilitySystemComponent* Asc = Actor ? Actor->FindComponentByClass<UAbilitySystemComponent>() : nullptr;
		return Asc && Asc->HasMatchingGameplayTag(NeoPlasmaTags::State_Plasmed);
	}

	const AEnemyPlasmaPool* PoolDefaults()
	{
		const TSubclassOf<ANeoPlasmaCore> Core = NeoPlasmaTest::LoadCoreClass();
		return Core ? Cast<AEnemyPlasmaPool>(Core.GetDefaultObject()->Blast.PoolClass.GetDefaultObject()) : nullptr;
	}

	/** Null without a pool or its status. */
	const UPlasmedEffect* StatusDefaults()
	{
		const AEnemyPlasmaPool* Pool = PoolDefaults();
		return Pool ? Pool->Status.GetDefaultObject() : nullptr;
	}

	AEnemyPlasmaPool* Spill(const ShootingTest::FWorldFixture& F, const FVector& Location, const AActor* Spared = nullptr)
	{
		const FTransform Place(Location);
		AEnemyPlasmaPool* Pool = F.World->SpawnActorDeferred<AEnemyPlasmaPool>(PoolDefaults()->GetClass(), Place);
		Pool->Spill(nullptr, Spared);
		Pool->FinishSpawning(Place);
		return Pool;
	}

	/** Damage of so many seconds in plasma. */
	float BurnOf(const UPlasmedEffect& Status, const float Seconds) { return Status.DamagePerSecond.GetTotal() * Seconds; }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorPlasmedGivenTest, "TypicalShooter.Ichor.Plasmed.PoolCoversWhoStandsInIt", ShootingTest::Flags)
bool FIchorPlasmedGivenTest::RunTest(const FString& Parameters)
{
	using namespace IchorPlasmedTest;
	if (!TestNotNull(TEXT("The pool has a status"), StatusDefaults()))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const float Radius = PoolDefaults()->PoolRadius;
	const USimpleDamageReceiverComponent* Inside = NeoPlasmaTest::SpawnVictim(F, FVector(0.4 * Radius, 0.0, 0.0));
	const USimpleDamageReceiverComponent* Outside = NeoPlasmaTest::SpawnVictim(F, FVector(1.6 * Radius, 0.0, 0.0));
	const USimpleDamageReceiverComponent* Spared = NeoPlasmaTest::SpawnVictim(F, FVector(0.0, 0.5 * Radius, 0.0));
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(-0.4 * Radius, 0.0, 0.0));
	const TWeakObjectPtr<ANeoPlasmaCore> Core = NeoPlasmaTest::Drop(F, FVector(0.0, -0.5 * Radius, 0.0));
	Spill(F, FVector::ZeroVector, Spared->GetOwner());
	F.Tick(PoolDefaults()->DamageInterval + 0.1f);
	TestTrue(TEXT("Who stands in it is plasmed"), IsPlasmed(Inside->GetOwner()));
	TestTrue(TEXT("... an enemy too"), IsPlasmed(Enemy));
	TestFalse(TEXT("... nobody outside"), IsPlasmed(Outside->GetOwner()));
	TestFalse(TEXT("... nor the one it spares"), IsPlasmed(Spared->GetOwner()));
	TestEqual(TEXT("The pool itself does not hurt"), NeoPlasmaTest::Lost(*Inside), 0.f);
	F.Tick(1.f);
	TestTrue(TEXT("The status does"), NeoPlasmaTest::Lost(*Inside) > 0.f && Enemy->GetHealth()->GetHealth() < Enemy->GetHealth()->GetMaxHealth());
	TestTrue(TEXT("A core lying in it does not go off"), Core.IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorPlasmedLastsTest, "TypicalShooter.Ichor.Plasmed.HoldsAWhileAfterThePool", ShootingTest::Flags)
bool FIchorPlasmedLastsTest::RunTest(const FString& Parameters)
{
	using namespace IchorPlasmedTest;
	const UPlasmedEffect* Status = StatusDefaults();
	if (!TestNotNull(TEXT("The pool has a status"), Status))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const USimpleDamageReceiverComponent* Victim = NeoPlasmaTest::SpawnVictim(F, FVector::ZeroVector);
	Spill(F, FVector::ZeroVector);
	F.Tick(1.5f);
	Victim->GetOwner()->SetActorLocation(FVector(3.0 * PoolDefaults()->PoolRadius, 0.0, 62.0));
	const float Before = NeoPlasmaTest::Lost(*Victim);
	F.Tick(0.7f * Status->GetDuration());
	TestTrue(TEXT("Out of the pool it holds on"), IsPlasmed(Victim->GetOwner()));
	TestTrue(TEXT("... and burns"), NeoPlasmaTest::Lost(*Victim) > Before);
	F.Tick(0.4f * Status->GetDuration());
	TestFalse(TEXT("Then it wears off"), IsPlasmed(Victim->GetOwner()));
	const float After = NeoPlasmaTest::Lost(*Victim);
	F.Tick(1.f);
	TestEqual(TEXT("... and burns no more"), NeoPlasmaTest::Lost(*Victim), After);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorPlasmedStackTest, "TypicalShooter.Ichor.Plasmed.IsOnlyProlonged", ShootingTest::Flags)
bool FIchorPlasmedStackTest::RunTest(const FString& Parameters)
{
	using namespace IchorPlasmedTest;
	const UPlasmedEffect* Status = StatusDefaults();
	if (!TestNotNull(TEXT("The pool has a status"), Status))
	{
		return false;
	}
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	const USimpleDamageReceiverComponent* Alone = NeoPlasmaTest::SpawnVictim(F, FVector::ZeroVector);
	const FVector Far(2000.0, 0.0, 0.0);
	const USimpleDamageReceiverComponent* Twice = NeoPlasmaTest::SpawnVictim(F, Far);
	Spill(F, FVector::ZeroVector);
	Spill(F, Far);
	Spill(F, Far + FVector(20.0, 0.0, 0.0));
	const float Seconds = 0.8f * PoolDefaults()->PoolTime;
	F.Tick(Seconds);
	TestEqual(TEXT("Two pools burn like one"), NeoPlasmaTest::Lost(*Twice), NeoPlasmaTest::Lost(*Alone), 0.01f);
	// Given anew many times meanwhile: neither the damage nor its rhythm is lost by that.
	const float Late = PoolDefaults()->DamageInterval + Status->GetPeriod() + 0.1f;
	TestTrue(FString::Printf(TEXT("It burns all the time (%.1f)"), NeoPlasmaTest::Lost(*Alone)),
		NeoPlasmaTest::Lost(*Alone) >= BurnOf(*Status, Seconds - Late) && NeoPlasmaTest::Lost(*Alone) <= BurnOf(*Status, Seconds));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorPlasmedLevelTest, "TypicalShooter.Ichor.Plasmed.BurnsTheSameAtEveryLevel", ShootingTest::Flags)
bool FIchorPlasmedLevelTest::RunTest(const FString& Parameters)
{
	using namespace IchorPlasmedTest;
	if (!TestNotNull(TEXT("The pool has a status"), StatusDefaults()))
	{
		return false;
	}
	TArray<float> Burnt;
	for (const float DamageScale : { 1.f, 3.f })
	{
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		const ANeoPlasmaCore* Core = NeoPlasmaTest::Drop(F, FVector::ZeroVector, FVector::ZeroVector, DamageScale);
		F.Tick(0.2f);
		NeoPlasmaTest::Shoot(*Core);
		const USimpleDamageReceiverComponent* Victim = NeoPlasmaTest::SpawnVictim(F, FVector::ZeroVector); // after the blast
		F.Tick(2.f);
		Burnt.Add(NeoPlasmaTest::Lost(*Victim));
	}
	TestTrue(TEXT("It burns"), Burnt[0] > 0.f);
	TestEqual(TEXT("... whoever the core came from"), Burnt[1], Burnt[0], 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorPlasmedArmorTest, "TypicalShooter.Ichor.Plasmed.ArmorCounts", ShootingTest::Flags)
bool FIchorPlasmedArmorTest::RunTest(const FString& Parameters)
{
	using namespace IchorPlasmedTest;
	const UPlasmedEffect* Status = StatusDefaults();
	if (!TestNotNull(TEXT("The pool has a status"), Status))
	{
		return false;
	}
	TArray<float> Burnt;
	for (const float Armor : { 0.f, 100.f })
	{
		const ShootingTest::FWorldFixture F(true);
		ATargetDummy* Dummy = F.World->SpawnActor<ATestDummy>();
		UAbilitySystemComponent* Asc = Dummy->GetAbilitySystemComponent();
		Asc->AddSpawnedAttribute(NewObject<UCharacterStatsAttributeSet>(Dummy));
		Asc->SetNumericAttributeBase(UCharacterStatsAttributeSet::GetArmorAttribute(), Armor);
		UPlasmedEffect::Give(*Dummy, Status->GetClass(), nullptr);
		F.Tick(Status->GetDuration() + 0.2f);
		Burnt.Add(Dummy->GetTotalDamageTaken());
	}
	TestTrue(TEXT("It burns"), Burnt[0] > 0.f);
	TestTrue(FString::Printf(TEXT("... less through armor (%.1f of %.1f)"), Burnt[1], Burnt[0]), Burnt[1] > 0.f && Burnt[1] < 0.9f * Burnt[0]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FIchorPlasmedLookTest, "TypicalShooter.Ichor.Plasmed.SeenOnTheBody", ShootingTest::Flags)
bool FIchorPlasmedLookTest::RunTest(const FString& Parameters)
{
	using namespace IchorPlasmedTest;
	const UPlasmedEffect* Status = StatusDefaults();
	const UMaterialInterface* Overlay = UNeoPlasmaSettings::Get().PlasmedOverlay.LoadSynchronous();
	if (!TestNotNull(TEXT("The pool has a status"), Status) || !TestNotNull(TEXT("The project settings have its look"), Overlay))
	{
		return false;
	}
	TestTrue(TEXT("It can lie over a skinned body"), Overlay->GetUsageByFlag(MATUSAGE_SkeletalMesh));
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	F.Tick(0.1f);
	TestNull(TEXT("Clean at first"), Enemy->GetMesh()->GetOverlayMaterial());
	UPlasmedEffect::Give(*Enemy, Status->GetClass(), nullptr);
	F.Tick(0.1f);
	TestTrue(TEXT("Plasma over the body"), Enemy->GetMesh()->GetOverlayMaterial() == Overlay);
	F.Tick(Status->GetDuration());
	TestNull(TEXT("Gone with the status"), Enemy->GetMesh()->GetOverlayMaterial());
	return true;
}

#endif
