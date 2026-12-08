// Tests for the arena puzzle triggers (ArenaPuzzles R2, R5): target, destructible object, button — counted only while
// armed, once, and back to the start on reset.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Shooting/SimpleDamageReceiverComponent.h"

namespace ArenaPuzzlesTriggersTest
{
	void Hit(AActor& Actor, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		IShotDamageReceiver::FindOnActor(&Actor)->ReceiveShotDamage(Damage, FHitResult());
	}

	/** Counts the trigger's Counted broadcasts. */
	TSharedRef<int32> Listen(AArenaPuzzleTrigger& Trigger)
	{
		TSharedRef<int32> Count = MakeShared<int32>(0);
		Trigger.GetCountedDelegate().AddLambda([Count](AArenaPuzzleTrigger*) { ++*Count; });
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesTargetTest, "TypicalShooter.ArenaPuzzles.Triggers.Target", ShootingTest::Flags)
bool FArenaPuzzlesTargetTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesTriggersTest;
	ShootingTest::FWorldFixture Fixture(true);
	AArenaTargetTrigger* Target = Fixture.World->SpawnActor<AArenaTargetTrigger>();
	const TSharedRef<int32> Counted = Listen(*Target);
	TestEqual(TEXT("Kind"), Target->GetKind(), EArenaTriggerKind::Target);

	Hit(*Target, 10.f);
	TestFalse(TEXT("Unarmed: a hit does not count"), Target->IsCounted());
	Target->SetArmed(true);
	Hit(*Target, 1.f);
	TestTrue(TEXT("Armed: any hit counts"), Target->IsCounted());
	Hit(*Target, 1.f);
	TestEqual(TEXT("Counted once"), *Counted, 1);

	Target->ResetTrigger();
	TestFalse(TEXT("Reset: not counted"), Target->IsCounted());
	Hit(*Target, 1.f);
	TestTrue(TEXT("Counts again after a reset"), Target->IsCounted());
	TestEqual(TEXT("Counted twice in all"), *Counted, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesDestructibleTest, "TypicalShooter.ArenaPuzzles.Triggers.Destructible", ShootingTest::Flags)
bool FArenaPuzzlesDestructibleTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesTriggersTest;
	ShootingTest::FWorldFixture Fixture(true);
	AArenaDestructibleTrigger* Object = Fixture.World->SpawnActor<AArenaDestructibleTrigger>();
	const float Durability = Object->GetDamageReceiver()->MaxDurability;
	TestEqual(TEXT("Kind"), Object->GetKind(), EArenaTriggerKind::Destructible);

	Hit(*Object, Durability * 2.f);
	TestFalse(TEXT("Unarmed: not destroyed"), Object->IsCounted());
	TestEqual(TEXT("Unarmed: durability restored"), Object->GetDamageReceiver()->GetDurability(), Durability);

	Object->SetArmed(true);
	Hit(*Object, Durability * 0.5f);
	TestFalse(TEXT("Damaged: still standing"), Object->IsCounted());
	Hit(*Object, Durability * 0.5f);
	TestTrue(TEXT("Durability used up: counted"), Object->IsCounted());
	TestFalse(TEXT("Destroyed: hidden"), Object->GetBody()->IsVisible());
	TestEqual(TEXT("Destroyed: no collision"), Object->GetBody()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	Object->ResetTrigger();
	TestFalse(TEXT("Reset: not counted"), Object->IsCounted());
	TestTrue(TEXT("Reset: visible again"), Object->GetBody()->IsVisible());
	TestNotEqual(TEXT("Reset: blocks again"), Object->GetBody()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestEqual(TEXT("Reset: full durability"), Object->GetDamageReceiver()->GetDurability(), Durability);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesButtonTest, "TypicalShooter.ArenaPuzzles.Triggers.Button", ShootingTest::Flags)
bool FArenaPuzzlesButtonTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesTriggersTest;
	ShootingTest::FWorldFixture Fixture(true);
	AArenaButtonTrigger* Button = Fixture.World->SpawnActor<AArenaButtonTrigger>();
	const TSharedRef<int32> Counted = Listen(*Button);
	TestEqual(TEXT("Kind"), Button->GetKind(), EArenaTriggerKind::Button);

	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	TestFalse(TEXT("Unarmed: pressing does not count"), Button->IsCounted());
	Button->SetArmed(true);
	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	TestTrue(TEXT("Armed: pressed"), Button->IsCounted());
	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	TestEqual(TEXT("Counted once"), *Counted, 1);
	TestTrue(TEXT("Its name says pressed"), IPlayerInteractive::Execute_GetInteractionName(Button).ToString().Contains(TEXT("pressed")));

	Button->ResetTrigger();
	TestFalse(TEXT("Reset: not pressed"), Button->IsCounted());
	return true;
}

#endif
