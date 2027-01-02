// The real scavenger and the real station, BP_Enemy_Scavenger with its tree and BP_RecyclingStation_Scrap (ServiceRobots R1-R3, R15):
// rules only, no numbers of the assets.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/DataValidation.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/ScavengerTestFixture.h"

namespace ScavengerFlowTest
{
	UClass* StationClass()
	{
		return LoadClass<ARecyclingStation>(nullptr, TEXT("/Game/Recycling/Blueprints/Common/Common/Common/BP_RecyclingStation_Scrap.BP_RecyclingStation_Scrap_C"));
	}

	bool InState(const AEnemyScavenger& Robot, const TCHAR* State)
	{
		const AEnemyAIController* Controller = Cast<AEnemyAIController>(Robot.GetController());
		return Controller && Controller->GetActiveStateNames().Contains(FName(State));
	}

	/** The clip that is played over its walking. */
	FString PlayedClip(const AEnemyScavenger& Robot)
	{
		const UAnimInstance* Anim = Robot.GetMesh()->GetAnimInstance();
		const UAnimMontage* Montage = Anim ? Anim->GetCurrentActiveMontage() : nullptr;
		const UAnimSequenceBase* Clip = Montage ? Montage->GetFirstAnimReference() : nullptr;
		return Clip ? Clip->GetName() : FString();
	}

#if WITH_EDITOR
	void CheckValid(FAutomationTestBase& Test, const UObject* Object)
	{
		FDataValidationContext Context;
		if (!Test.TestNotNull(TEXT("Asset"), Object) || Object->IsDataValid(Context) != EDataValidationResult::Invalid)
		{
			return;
		}
		for (const FDataValidationContext::FIssue& Issue : Context.GetIssues())
		{
			Test.AddError(FString::Printf(TEXT("%s: %s"), *Object->GetName(), *Issue.Message.ToString()));
		}
	}
#endif
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerContentTest, "TypicalShooter.ServiceRobots.Scavenger.Content.Valid", ShootingTest::Flags)
bool FScavengerContentTest::RunTest(const FString& Parameters)
{
	const UClass* Robot = EnemyTypesTestContent::LoadTypeClass(TEXT("Scavenger"));
	const UClass* Station = ScavengerFlowTest::StationClass();
	if (!TestNotNull(TEXT("BP_Enemy_Scavenger"), Robot) || !TestNotNull(TEXT("BP_RecyclingStation_Scrap"), Station))
	{
		return false;
	}
	ScavengerFlowTest::CheckValid(*this, Robot->GetDefaultObject());
	ScavengerFlowTest::CheckValid(*this, Station->GetDefaultObject());
	ScavengerFlowTest::CheckValid(*this, Station->GetDefaultObject<ARecyclingStation>()->Type);
	return true;
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerDeliversTest, "TypicalShooter.ServiceRobots.Scavenger.Flow.BringsCargo", ShootingTest::Flags)
bool FScavengerDeliversTest::RunTest(const FString& Parameters)
{
	using namespace ScavengerFlowTest;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("Scavenger"));
	UClass* Stations = StationClass();
	if (!TestNotNull(TEXT("BP_Enemy_Scavenger"), Class) || !TestNotNull(TEXT("BP_RecyclingStation_Scrap"), Stations))
	{
		return false;
	}
	const ScavengerTest::FScene S;
	AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 0.f, Class);
	const TWeakObjectPtr<AEnemyScavenger> Alive = &Robot;
	ARecyclingStation* Station = S.F.World->SpawnActor<ARecyclingStation>(Stations, FVector(900.0, 0.0, 0.0), FRotator(0.0, 180.0, 0.0));
	TestTrue(TEXT("Empty: wanders"), S.Until([&Robot] { return InState(Robot, TEXT("Wander")); }, 1.f));
	Robot.GetCargo()->Add(RecyclingTags::Cargo_Scrap, 2.f);
	TestTrue(TEXT("With cargo: goes to the station"), S.Until([&Robot] { return InState(Robot, TEXT("Approach")); }, 1.f));
	TestTrue(TEXT("Goes in"), S.Until([&Robot] { return InState(Robot, TEXT("Dock")); }, 15.f));
	TestTrue(TEXT("The clip of going in"), S.Until([&Robot] { return PlayedClip(Robot) == TEXT("A_Scavenger_DockIn"); }, 2.f));
	TestTrue(TEXT("Inside"), S.Until([Station] { return !Station->IsFree(); }, 3.f));
	TestTrue(TEXT("The clip of standing there"), S.Until([&Robot] { return PlayedClip(Robot) == TEXT("A_Scavenger_Docked"); }, 0.5f));
	TestTrue(TEXT("Later it is gone"), S.Until([&Alive, Station] { return !Alive.IsValid() && Station->IsFree(); }, 20.f));
	TestFalse(TEXT("The tray is not empty"), Station->GetTray()->GetPlacedItems().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerCollectsTest, "TypicalShooter.ServiceRobots.Scavenger.Flow.CollectsScrap", ShootingTest::Flags)
bool FScavengerCollectsTest::RunTest(const FString& Parameters)
{
	using namespace ScavengerFlowTest;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("Scavenger"));
	if (!TestNotNull(TEXT("BP_Enemy_Scavenger"), Class))
	{
		return false;
	}
	const ScavengerTest::FScene S;
	const AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 0.f, Class);
	const auto FilledCells = [&Robot]
	{
		int32 Filled = 0;
		for (const UStaticMeshComponent* Part : TInlineComponentArray<UStaticMeshComponent*>(&Robot))
		{
			Filled += Part->GetName().StartsWith(TEXT("TankCell")) && Part->GetStaticMesh() ? 1 : 0;
		}
		return Filled;
	};
	TestEqual(TEXT("The tank is empty"), FilledCells(), 0);
	UScrapPileSubsystem* Scrap = S.F.World->GetSubsystem<UScrapPileSubsystem>();
	TestTrue(TEXT("A pile"), Scrap->Leave(1.f, FVector(900.0, 0.0, 50.0), 0.0));
	TestTrue(TEXT("Grinds it"), S.Until([&Robot] { return InState(Robot, TEXT("Shred")); }, 15.f));
	TestTrue(TEXT("The clip of grinding"), S.Until([&Robot] { return PlayedClip(Robot) == TEXT("A_Scavenger_Shred"); }, 0.3f));
	TestTrue(TEXT("It is in the tank"), S.Until([&Robot] { return !Robot.GetCargo()->IsEmpty(); }, 3.f));
	TestTrue(TEXT("The pile is gone"), Scrap->GetPiles().IsEmpty());
	TestEqual(TEXT("One cell is seen filled"), FilledCells(), 1);
	TestTrue(TEXT("Nothing more to do: wanders"), S.Until([&Robot] { return InState(Robot, TEXT("Wander")); }, 2.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerKilledTest, "TypicalShooter.ServiceRobots.Scavenger.Flow.CargoDiesWithIt", ShootingTest::Flags)
bool FScavengerKilledTest::RunTest(const FString& Parameters)
{
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("Scavenger"));
	if (!TestNotNull(TEXT("BP_Enemy_Scavenger"), Class))
	{
		return false;
	}
	const ScavengerTest::FScene S;
	AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 3.f, Class);
	EnemiesTest::WaitUntilAppeared(S.F);
	EnemiesTest::Hit(&Robot, 100000.f);
	TestTrue(TEXT("Killed"), Robot.IsDead());
	const UScrapPileSubsystem* Scrap = S.F.World->GetSubsystem<UScrapPileSubsystem>();
	TestTrue(TEXT("It falls to scrap"), S.Until([Scrap] { return !Scrap->GetPiles().IsEmpty(); }, 15.f));
	S.F.Tick(1.f);
	float Left = 0.f;
	for (const AScrapPile* Pile : Scrap->GetPiles())
	{
		Left += Pile->GetAmount();
	}
	TestTrue(TEXT("Its own scrap only"), Left > 0.f && Left <= 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerFightsTest, "TypicalShooter.ServiceRobots.Scavenger.Flow.AnswersShot", ShootingTest::Flags)
bool FScavengerFightsTest::RunTest(const FString& Parameters)
{
	using namespace ScavengerFlowTest;
	UClass* Class = EnemyTypesTestContent::LoadTypeClass(TEXT("Scavenger"));
	if (!TestNotNull(TEXT("BP_Enemy_Scavenger"), Class))
	{
		return false;
	}
	const ScavengerTest::FScene S;
	const AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 0.f, Class);
	ACharacter& Player = S.AddPlayer(FVector(900.0, 0.0, 0.0));
	TestFalse(TEXT("It leaves a player alone"), S.Until([&Robot] { return InState(Robot, TEXT("Fight")) || InState(Robot, TEXT("Lunge")); }, 2.f));
	Robot.GetAlert()->Provoke(Player);
	TestTrue(TEXT("Shot at: fights"), S.Until([&Robot] { return InState(Robot, TEXT("Fight")); }, 1.f));
	TestTrue(TEXT("Jumps at the player"), S.Until([&Robot] { return InState(Robot, TEXT("Lunge")); }, 9.f));
	TestTrue(TEXT("Holds them for the whole cycle: a bone is in the tank"), S.Until([&Robot] { return !Robot.GetCargo()->IsEmpty(); }, 15.f));
	TestTrue(TEXT("Calms down and wanders"), S.Until([&Robot] { return InState(Robot, TEXT("Wander")) && !Robot.GetAlert()->IsAttacking(); }, 20.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerStaggeredTest, "TypicalShooter.ServiceRobots.Scavenger.Flow.StaggerBreaksLunge", ShootingTest::Flags)
bool FScavengerStaggeredTest::RunTest(const FString& Parameters)
{
	using namespace ScavengerFlowTest;
	const ScavengerTest::FScene S;
	AEnemyScavenger& Robot = S.AddScavenger(FVector::ZeroVector, 0.f, EnemyTypesTestContent::LoadTypeClass(TEXT("Scavenger")));
	Robot.GetAlert()->Provoke(S.AddPlayer(FVector(900.0, 0.0, 0.0)));
	const UEnemyAbility* Lunge = Robot.GetAbilities()->Find(EnemyTags::Ability_Lunge);
	TestTrue(TEXT("Jumps at the player"), S.Until([&Robot] { return InState(Robot, TEXT("Lunge")); }, 9.f) && Lunge->IsActive());
	EnemiesTest::Hit(&Robot, 0.4f * Robot.GetHealth()->GetMaxHealth());
	TestTrue(TEXT("Hit hard: staggered, the lunge is over"), S.Until([&Robot] { return InState(Robot, TEXT("Staggered")); }, 0.3f) && !Lunge->IsActive());
	TestTrue(TEXT("Then it fights on"), S.Until([&Robot] { return InState(Robot, TEXT("Fight")); }, 3.f));
	return true;
}

#endif
