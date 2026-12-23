// Tests for the arena puzzle triggers (ArenaPuzzles R2, R5): target, destructible object, button — counted only while
// armed, once, and back to the start on reset.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/LevelThemeSettings.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace ArenaPuzzlesTriggersTest
{
	void Hit(AActor& Actor, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		IShotDamageReceiver::FindOnActor(&Actor)->ReceiveShotDamage(Damage, FHitResult());
	}

	/** Counts how often the trigger gets counted. */
	TSharedRef<int32> Listen(AArenaPuzzleTrigger& Trigger)
	{
		TSharedRef<int32> Count = MakeShared<int32>(0);
		Trigger.GetStates()->GetPoweringChangedDelegate().AddLambda([Count](const ULevelStateComponent* States) { *Count += States->IsPowering() ? 1 : 0; });
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesTargetTest, "TypicalShooter.ArenaPuzzles.Triggers.Target", ShootingTest::Flags)
bool FArenaPuzzlesTargetTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesTriggersTest;
	ShootingTest::FWorldFixture Fixture(true);
	AArenaTargetTrigger* Target = TileTestContent::SpawnSlotObject<AArenaTargetTrigger>(*Fixture.World, ELevelSlotKind::Target);
	const TSharedRef<int32> Counted = Listen(*Target);
	TestEqual(TEXT("Kind"), Target->GetKind(), EArenaTriggerKind::Target);

	Target->GetStates()->SetNeedsPower(true);
	Hit(*Target, 10.f);
	TestFalse(TEXT("No power: a hit does not count"), Target->IsCounted());
	Target->GetStates()->SetNeedsPower(false);
	Hit(*Target, 1.f);
	TestTrue(TEXT("Powered: any hit counts"), Target->IsCounted());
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
	AArenaDestructibleTrigger* Object = TileTestContent::SpawnSlotObject<AArenaDestructibleTrigger>(*Fixture.World, ELevelSlotKind::Destructible);
	const float Durability = Object->GetDamageReceiver()->MaxDurability;
	TestEqual(TEXT("Kind"), Object->GetKind(), EArenaTriggerKind::Destructible);

	Object->GetStates()->SetNeedsPower(true);
	Hit(*Object, Durability * 2.f);
	TestFalse(TEXT("No power: not destroyed"), Object->IsCounted());
	TestEqual(TEXT("No power: durability restored"), Object->GetDamageReceiver()->GetDurability(), Durability);

	Object->GetStates()->SetNeedsPower(false);
	Hit(*Object, Durability * 0.5f);
	TestFalse(TEXT("Damaged: still standing"), Object->IsCounted());
	Hit(*Object, Durability * 0.5f);
	TestTrue(TEXT("Durability used up: counted"), Object->IsCounted());
	TestFalse(TEXT("Destroyed: hidden"), TileTestContent::GetBody(*Object)->IsVisible());
	TestEqual(TEXT("Destroyed: no collision"), TileTestContent::GetBody(*Object)->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	Object->ResetTrigger();
	TestFalse(TEXT("Reset: not counted"), Object->IsCounted());
	TestTrue(TEXT("Reset: visible again"), TileTestContent::GetBody(*Object)->IsVisible());
	TestNotEqual(TEXT("Reset: blocks again"), TileTestContent::GetBody(*Object)->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	TestEqual(TEXT("Reset: full durability"), Object->GetDamageReceiver()->GetDurability(), Durability);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesButtonTest, "TypicalShooter.ArenaPuzzles.Triggers.Button", ShootingTest::Flags)
bool FArenaPuzzlesButtonTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesTriggersTest;
	ShootingTest::FWorldFixture Fixture(true);
	AArenaButtonTrigger* Button = TileTestContent::SpawnSlotObject<AArenaButtonTrigger>(*Fixture.World, ELevelSlotKind::Button);
	const TSharedRef<int32> Counted = Listen(*Button);
	TestEqual(TEXT("Kind"), Button->GetKind(), EArenaTriggerKind::Button);

	Button->GetStates()->SetNeedsPower(true);
	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	TestFalse(TEXT("No power: pressing does not count"), Button->IsCounted());
	Button->GetStates()->SetNeedsPower(false);
	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	TestTrue(TEXT("Powered: pressed"), Button->IsCounted());
	IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	TestEqual(TEXT("Counted once"), *Counted, 1);
	TestTrue(TEXT("Its name says pressed"), IPlayerInteractive::Execute_GetInteractionName(Button).ToString().Contains(TEXT("pressed")));

	Button->ResetTrigger();
	TestFalse(TEXT("Reset: not pressed"), Button->IsCounted());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesTriggerLookTest, "TypicalShooter.ArenaPuzzles.Triggers.Look", ShootingTest::Flags)
bool FArenaPuzzlesTriggerLookTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesTriggersTest;
	ShootingTest::FWorldFixture Fixture(true);
	const FVector Spot(300.f, 200.f, 50.f);
	FLevelThemeColors Theme;
	Theme.bBaseColor = Theme.bAccentColor = true;
	Theme.BaseColor = FLinearColor(0.2f, 0.1f, 0.05f);
	Theme.AccentColor = FLinearColor(1.f, 0.4f, 0.f);
	for (UClass* Class : {TileTestContent::GetSlotPrefab(ELevelSlotKind::Target), TileTestContent::GetSlotPrefab(ELevelSlotKind::Destructible),
		TileTestContent::GetSlotPrefab(ELevelSlotKind::Button)})
	{
		AArenaPuzzleTrigger* Trigger = Fixture.World->SpawnActorDeferred<AArenaPuzzleTrigger>(Class, FTransform(Spot));
		Trigger->SetTint(Theme);
		Trigger->FinishSpawning(FTransform(Spot));
		const FString Name = Class->GetName();
		const FBox Bounds = TileTestContent::GetBody(*Trigger)->Bounds.GetBox();
		TestTrue(Name + TEXT(": stands on the floor of its spot"), FMath::IsNearlyEqual(Bounds.Min.Z, Spot.Z, 1.0));
		TestTrue(Name + TEXT(": decor-sized, not a whole tile cube"), Bounds.GetSize().GetMin() < 99.0 && Bounds.GetSize().Z > 30.0);
		const UMaterialInstanceDynamic* Idle = Cast<UMaterialInstanceDynamic>(TileTestContent::GetBody(*Trigger)->GetMaterial(0));
		FLinearColor Base;
		if (TestNotNull(Name + TEXT(": idle look tinted by the arena's theme"), Idle))
		{
			TestTrue(Name + TEXT(": base colour"), Idle->GetVectorParameterValue(FMaterialParameterInfo(ULevelThemeSettings::Get().BaseParameter), Base)
				&& Base.Equals(Theme.BaseColor));
		}
		Trigger->GetStates()->SetNeedsPower(false);
		if (AArenaButtonTrigger* Button = Cast<AArenaButtonTrigger>(Trigger))
		{
			IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
		}
		else
		{
			Hit(*Trigger, 1000.f);
		}
		TestTrue(Name + TEXT(": counted"), Trigger->IsCounted());
		TestFalse(Name + TEXT(": counted look is not the idle one"), TileTestContent::GetBody(*Trigger)->GetMaterial(0) == Idle);
		Trigger->ResetTrigger();
		const UMaterialInstanceDynamic* Again = Cast<UMaterialInstanceDynamic>(TileTestContent::GetBody(*Trigger)->GetMaterial(0));
		TestTrue(Name + TEXT(": reset: tinted again"), Again && Again->GetVectorParameterValue(FMaterialParameterInfo(ULevelThemeSettings::Get().BaseParameter), Base)
			&& Base.Equals(Theme.BaseColor));
	}
	return true;
}

#endif
