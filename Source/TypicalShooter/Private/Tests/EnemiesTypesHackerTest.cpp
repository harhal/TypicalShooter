// Tests for the hacker (enemy tactics R16, R25): with the player in sight its ability channels a visible beam that
// hurts the player and, completed, disables a receiver slot for HackDuration; enough damage to it, a lost line of sight
// (longer than the grace time), a hit on its antenna (core) or a stop break the channel - no debuff then. A disabled
// weapon slot holds the player's fire.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Abilities/EnemyChannelAbility.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/Character.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/ShootingAbilityFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesHackerTest
{
	struct FScene
	{
		AEnemyHacker* Hacker = nullptr;
		ACharacter* Target = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;
		UReceiverCooldownsComponent* Cooldowns = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Hacker = F.World->SpawnActor<ATestEnemyHacker>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Target = F.World->SpawnActor<ACharacter>(FVector(900.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Receiver = NewObject<USimpleDamageReceiverComponent>(Target);
			Receiver->MaxDurability = 100.f;
			Receiver->RegisterComponent();
			Cooldowns = NewObject<UReceiverCooldownsComponent>(Target);
			Cooldowns->RegisterComponent();
			F.Tick(0.3f);
		}

		UEnemyChannelAbility& Ability() const { return *TestEnemies::Ability<UEnemyChannelAbility>(*Hacker, EnemyTags::Ability_Channel); }

		bool Channel() const { return Hacker->GetAbilities()->Use(EnemyTags::Ability_Channel, Target); }

		float TargetLost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }

		int32 DisabledSlots() const
		{
			int32 Count = 0;
			for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
			{
				Count += Cooldowns->GetRemaining(Slot) > 0.f ? 1 : 0;
			}
			return Count;
		}

		bool IsBeamShown() const
		{
			const UStaticMeshComponent* Beam = Hacker->GetBeam()->GetBeamMesh();
			return Beam && Beam->IsVisible();
		}

		AActor* SpawnWall(const ShootingTest::FWorldFixture& F) const
		{
			AActor* Wall = F.World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
			Box->SetBoxExtent(FVector(20.f, 300.f, 400.f));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetRootComponent(Box);
			Box->RegisterComponent();
			Box->SetWorldLocation(FVector(450.f, 0.f, 400.f));
			return Wall;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerDefaultsTest, "TypicalShooter.Enemies.Types.Hacker.Defaults", ShootingTest::Flags)
bool FEnemiesTypesHackerDefaultsTest::RunTest(const FString& Parameters)
{
	const AEnemyHacker* Hacker = GetDefault<ATestEnemyHacker>();
	TestTrue(TEXT("No gun"), Hacker->AttackAbility == nullptr);
	TestNotNull(TEXT("A telegraph"), Hacker->GetTelegraph());
	TestNotNull(TEXT("A beam"), Hacker->GetBeam());
	const UEnemyWeakSpotComponent* Antenna = Hacker->GetAntenna();
	TestTrue(TEXT("Its antenna is a core"), Antenna && Antenna->Kind == EEnemyWeakSpotKind::Core);
	TestTrue(TEXT("Apart from the head"), Antenna && Antenna != Hacker->GetHeadWeakSpot());
	TestTrue(TEXT("Takes cover like the shooter"), Hacker->CoverUse.Cover == EEnemyCoverUse::Always);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerChannelTest, "TypicalShooter.Enemies.Types.Hacker.ChannelHacks", ShootingTest::Flags)
bool FEnemiesTypesHackerChannelTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesHackerTest::FScene S(F);
	S.Channel();
	TestTrue(TEXT("Channels"), S.Hacker->IsChanneling());
	TestTrue(TEXT("Telegraphed at the player"), S.Hacker->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Channel
		&& S.Hacker->GetTelegraph()->GetTelegraph().Target == S.Target);
	F.Tick(0.1f);
	TestTrue(TEXT("A beam to the player"), S.IsBeamShown());
	F.Tick(S.Ability().ChannelTime * 0.5f);
	TestTrue(TEXT("The player is hurt while it channels"), S.TargetLost() > 0.f);
	TestEqual(TEXT("No debuff yet"), S.DisabledSlots(), 0);
	F.Tick(S.Ability().ChannelTime * 0.5f + 0.1f);
	TestFalse(TEXT("Channel over"), S.Hacker->IsChanneling());
	TestEqual(TEXT("One receiver slot disabled"), S.DisabledSlots(), 1);
	bool bLongEnough = false;
	for (const EReceiverSlot Slot : ReceiverSlots::GetAll())
	{
		bLongEnough |= S.Cooldowns->GetRemaining(Slot) >= S.Ability().HackDuration - 0.5f; // checked a few ticks after the channel ended
	}
	TestTrue(TEXT("For HackDuration"), bLongEnough);
	F.Tick(0.1f);
	TestFalse(TEXT("No beam"), S.IsBeamShown());
	S.Channel();
	TestFalse(TEXT("Cooling down"), S.Hacker->IsChanneling());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerBreakTest, "TypicalShooter.Enemies.Types.Hacker.Breaks", ShootingTest::Flags)
bool FEnemiesTypesHackerBreakTest::RunTest(const FString& Parameters)
{
	using EnemiesTypesHackerTest::FScene;
	{
		const ShootingTest::FWorldFixture F(true);
		const FScene S(F);
		S.Channel();
		F.Tick(0.3f);
		EnemiesTest::Hit(S.Hacker, S.Ability().BreakDamage * 0.5f);
		F.Tick(0.1f);
		TestTrue(TEXT("Little damage: goes on"), S.Hacker->IsChanneling());
		EnemiesTest::Hit(S.Hacker, S.Ability().BreakDamage * 0.6f);
		F.Tick(0.1f);
		TestFalse(TEXT("Enough damage: broken"), S.Hacker->IsChanneling());
		F.Tick(S.Ability().ChannelTime);
		TestEqual(TEXT("No debuff"), S.DisabledSlots(), 0);
	}
	{
		const ShootingTest::FWorldFixture F(true);
		const FScene S(F);
		S.Channel();
		AActor* Wall = S.SpawnWall(F);
		F.Tick(S.Ability().GraceTime * 0.5f);
		Wall->Destroy();
		F.Tick(0.2f);
		TestTrue(TEXT("Brief cover: goes on"), S.Hacker->IsChanneling());
		S.SpawnWall(F);
		F.Tick(S.Ability().GraceTime + 0.2f);
		TestFalse(TEXT("Out of sight too long: broken"), S.Hacker->IsChanneling());
		F.Tick(S.Ability().ChannelTime);
		TestEqual(TEXT("No debuff"), S.DisabledSlots(), 0);
	}
	{
		const ShootingTest::FWorldFixture F(true);
		const FScene S(F);
		S.Channel();
		F.Tick(0.3f);
		S.Hacker->GetAntenna()->NotifyHit(S.Hacker->GetAntenna()->GetComponentLocation());
		TestFalse(TEXT("Antenna hit: broken"), S.Hacker->IsChanneling());
		TestFalse(TEXT("No sign"), S.Hacker->GetTelegraph()->IsTelegraphing());
		F.Tick(S.Ability().ChannelTime);
		TestEqual(TEXT("No debuff"), S.DisabledSlots(), 0);
	}
	const ShootingTest::FWorldFixture F(true);
	const FScene S(F);
	S.Channel();
	F.Tick(0.3f);
	S.Hacker->StopAttack();
	TestFalse(TEXT("A stop breaks it"), S.Hacker->IsChanneling());
	F.Tick(S.Ability().ChannelTime);
	TestEqual(TEXT("No debuff"), S.DisabledSlots(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerWeaponTest, "TypicalShooter.Enemies.Types.Hacker.DisabledWeaponHoldsFire", ShootingTest::Flags)
bool FEnemiesTypesHackerWeaponTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const ShootingAbilityTest::FShooter Shooter(F, EAttackSlot::Primary);
	Shooter.Setup(EAttackSlot::Primary, 1.f, 0.f, 0.5f, 1.f);
	UReceiverCooldownsComponent* Cooldowns = NewObject<UReceiverCooldownsComponent>(Shooter.Asc->GetOwner());
	Cooldowns->RegisterComponent();
	Cooldowns->StartCooldown(EReceiverSlot::Weapon, 4.f);
	TestFalse(TEXT("Weapon slot disabled: no shot"), Shooter.Activate());
	Cooldowns->StartCooldown(EReceiverSlot::Weapon, 0.f);
	TestTrue(TEXT("Ready again: fires"), Shooter.Activate());
	return true;
}

#endif
