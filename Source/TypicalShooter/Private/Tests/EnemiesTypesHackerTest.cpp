// Tests for the hacker (enemy tactics R16, Docs/Features/HackerBody.md R8, R16): with the player in sight its ability channels a
// visible beam that, completed, hurts the player once and jams a slot of its inventory, hidden or not; enough damage
// to it or a stop break the channel - no damage and no jam then.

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
#include "Enemies/Types/EnemyHack.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/ItemBuildSlotsFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesHackerTest
{
	struct FScene
	{
		AEnemyHacker* Hacker = nullptr;
		ACharacter* Target = nullptr;
		USimpleDamageReceiverComponent* Receiver = nullptr;
		USlotHeatComponent* Heat = nullptr;
		/** The weapon in the centre, the shield at (3, 0). */
		int32 NumSlots = 0;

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
			ArmTarget();
			F.Tick(0.3f);
		}

		UEnemyChannelAbility& Ability() const { return *TestEnemies::Ability<UEnemyChannelAbility>(*Hacker, EnemyTags::Ability_Channel); }

		bool Channel() const { return Hacker->GetAbilities()->Use(EnemyTags::Ability_Channel, Target); }

		float TargetLost() const { return Receiver->MaxDurability - Receiver->GetDurability(); }

		/** A weapon and a shield that jam at 100 and take 100 s to cool. */
		void ArmTarget()
		{
			using namespace ItemBuildFixture;
			const auto Heating = [](const TCHAR* RoleName)
			{
				FItem Item(RoleName, {});
				Item.Own(TEXT("MaxHeat"), 100.f);
				Item.Own(TEXT("Cooling"), 1.f);
				return Item;
			};
			UInventorySlotLayout* Layout = NewObject<UInventorySlotLayout>();
			Layout->Radius = 4;
			Layout->Slots = { { FHhAxialCoord(0, 0), Role(TEXT("Weapon")) }, { FHhAxialCoord(3, 0), Role(TEXT("Shield")) } };
			NumSlots = Layout->Slots.Num();
			UInventoryComponent* Inventory = NewObject<UInventoryComponent>(Target);
			Inventory->RegisterComponent();
			Inventory->SetSlots(Layout, { 0, 1 });
			NewObject<UItemBuildComponent>(Target)->RegisterComponent();
			Heat = NewObject<USlotHeatComponent>(Target);
			Heat->RegisterComponent();
			Inventory->AddItem(Manifest(Heating(TEXT("Weapon"))), FHhAxialCoord(0, 0));
			Inventory->AddItem(Manifest(Heating(TEXT("Shield"))), FHhAxialCoord(3, 0));
		}

		int32 JammedSlots() const
		{
			int32 Count = 0;
			for (int32 Slot = 0; Slot < NumSlots; ++Slot)
			{
				Count += Heat->IsJammed(Slot) ? 1 : 0;
			}
			return Count;
		}

		bool IsBeamShown() const
		{
			const UStaticMeshComponent* Beam = Hacker->GetBeam()->GetBeamMesh();
			return Beam && Beam->IsVisible();
		}

		void SpawnWall(const ShootingTest::FWorldFixture& F) const
		{
			AActor* Wall = F.World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
			Box->SetBoxExtent(FVector(20.f, 300.f, 400.f));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetRootComponent(Box);
			Box->RegisterComponent();
			Box->SetWorldLocation(FVector(450.f, 0.f, 400.f));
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
	TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(Hacker);
	TestTrue(TEXT("The head is its only weak spot"), Spots.Num() == 1 && Spots[0] == Hacker->GetHeadWeakSpot());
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
	TestEqual(TEXT("No damage while it channels"), S.TargetLost(), 0.f);
	TestEqual(TEXT("No jam yet"), S.JammedSlots(), 0);
	F.Tick(S.Ability().ChannelTime * 0.5f + 0.1f);
	TestFalse(TEXT("Channel over"), S.Hacker->IsChanneling());
	TestTrue(TEXT("The hack hurts"), S.Ability().HackDamage > 0.f);
	TestEqual(TEXT("... once"), S.TargetLost(), S.Ability().HackDamage, 0.01f);
	TestEqual(TEXT("One slot jammed"), S.JammedSlots(), 1);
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
		TestFalse(TEXT("No sign"), S.Hacker->GetTelegraph()->IsTelegraphing());
		TestEqual(TEXT("No jam"), S.JammedSlots(), 0);
		TestEqual(TEXT("No damage"), S.TargetLost(), 0.f);
	}
	const ShootingTest::FWorldFixture F(true);
	const FScene S(F);
	S.Channel();
	F.Tick(0.3f);
	S.Hacker->StopAttack();
	TestFalse(TEXT("A stop breaks it"), S.Hacker->IsChanneling());
	F.Tick(S.Ability().ChannelTime);
	TestEqual(TEXT("No jam"), S.JammedSlots(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerHiddenTest, "TypicalShooter.Enemies.Types.Hacker.HidingDoesNotBreak", ShootingTest::Flags)
bool FEnemiesTypesHackerHiddenTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesHackerTest::FScene S(F);
	S.Channel();
	S.SpawnWall(F);
	F.Tick(S.Ability().ChannelTime * 0.9f);
	TestTrue(TEXT("The player hid: goes on"), S.Hacker->IsChanneling());
	F.Tick(S.Ability().ChannelTime * 0.1f + 0.1f);
	TestEqual(TEXT("Hurt behind the wall"), S.TargetLost(), S.Ability().HackDamage, 0.01f);
	TestEqual(TEXT("... and hacked"), S.JammedSlots(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerRadiusTest, "TypicalShooter.Enemies.Types.Hacker.Radius", ShootingTest::Flags)
bool FEnemiesTypesHackerRadiusTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesHackerTest::FScene S(F);
	const float Radius = S.Ability().HackRadius;
	const float Start = Radius * S.Ability().StartShare;
	if (!TestTrue(TEXT("Starts well inside the radius"), Start > 0.f && Start < Radius))
	{
		return false;
	}
	const auto PlaceTarget = [&S](const float Distance)
	{
		S.Target->SetActorLocation(S.Hacker->GetActorLocation() + FVector(Distance, 0.f, 0.f));
	};
	PlaceTarget(Start + 50.f);
	S.Channel();
	TestFalse(TEXT("In the radius but too far to start"), S.Hacker->IsChanneling());
	PlaceTarget(Start - 50.f);
	S.Channel();
	TestTrue(TEXT("Close enough: starts"), S.Hacker->IsChanneling());
	PlaceTarget(Radius - 50.f);
	F.Tick(0.1f);
	TestTrue(TEXT("Farther, still in the radius: goes on"), S.Hacker->IsChanneling());
	PlaceTarget(Radius + 50.f);
	F.Tick(0.1f);
	TestFalse(TEXT("Out of the radius: broken"), S.Hacker->IsChanneling());
	F.Tick(S.Ability().ChannelTime);
	TestEqual(TEXT("No damage"), S.TargetLost(), 0.f);
	TestEqual(TEXT("No jam"), S.JammedSlots(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerPlaceTest, "TypicalShooter.Enemies.Types.Hacker.StandsWhereItCanHack", ShootingTest::Flags)
bool FEnemiesTypesHackerPlaceTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesHackerTest::FScene S(F);
	const AEnemyHacker* Hacker = GetDefault<AEnemyHacker>(EnemyTypesTestContent::LoadTypeClass(TEXT("Hacker")));
	TestTrue(TEXT("Hides only behind high covers"), Hacker->CoverUse.bHighOnly);
	for (const EEnemyRole Role : Hacker->AllowedRoles)
	{
		TestTrue(*FString::Printf(TEXT("Role %s: no farther than a hack starts"), *UEnum::GetValueAsString(Role)),
			Hacker->GetRoleBand(Role).Max <= S.Ability().HackRadius * S.Ability().StartShare);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesHackerSlotTest, "TypicalShooter.Enemies.Types.Hacker.JamsAWorkingSlot", ShootingTest::Flags)
bool FEnemiesTypesHackerSlotTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const EnemiesTypesHackerTest::FScene S(F);
	const auto Roles = [](std::initializer_list<const TCHAR*> Names)
	{
		FGameplayTagContainer Made;
		for (const TCHAR* Name : Names)
		{
			Made.AddTag(ItemBuildFixture::Role(Name));
		}
		return Made;
	};
	TestFalse(TEXT("A slot the target does not have"), EnemyHack::JamRandomSlot(*S.Target, Roles({ TEXT("Rebirth") })).IsSet());
	TestEqual(TEXT("Only a slot of the named roles"), EnemyHack::JamRandomSlot(*S.Target, Roles({ TEXT("Shield") })).Get(INDEX_NONE), 1);
	TestTrue(TEXT("... jams"), S.Heat->IsJammed(1));
	TestEqual(TEXT("A jammed slot is not picked again"), EnemyHack::JamRandomSlot(*S.Target, Roles({ TEXT("Weapon"), TEXT("Shield") })).Get(INDEX_NONE), 0);
	TestFalse(TEXT("Nothing left to jam"), EnemyHack::JamRandomSlot(*S.Target, Roles({ TEXT("Weapon"), TEXT("Shield") })).IsSet());
	return true;
}

#endif
