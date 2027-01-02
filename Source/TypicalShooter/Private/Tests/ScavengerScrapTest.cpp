// The scavenger collects scrap (ServiceRobots R15, R18, R19): which pile, how much of it, when it goes to the station; what its tank shows.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Recycling/CargoCellsComponent.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Tests/ScavengerTestFixture.h"
#include "Tests/ScrapTestFixture.h"

namespace ScavengerScrapTest
{
	struct FScrapScene
	{
		const ScrapTest::FSettingsScope Settings;
		const ScavengerTest::FScene Robots;

		AScrapPile* AddPile(const FVector& Floor, const float Amount) const
		{
			UScrapPileSubsystem* Scrap = Robots.F.World->GetSubsystem<UScrapPileSubsystem>();
			return Scrap->Leave(Amount, Floor + FVector(0.0, 0.0, 50.0), 0.0) ? Scrap->GetPiles().Last() : nullptr;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerFindsScrapTest, "TypicalShooter.ServiceRobots.Scavenger.Scrap.NearestPileUntilFull", ShootingTest::Flags)
bool FScavengerFindsScrapTest::RunTest(const FString& Parameters)
{
	const ScavengerScrapTest::FScrapScene S;
	AEnemyScavenger& Robot = S.Robots.AddScavenger(FVector::ZeroVector, 1.f);
	ARecyclingStation& Station = S.Robots.AddStation(FVector(-1000.0, 0.0, 0.0));
	TestTrue(TEXT("Nothing lies about: to the station"), Robot.ChooseTarget() == &Station);
	AScrapPile* Far = S.AddPile(FVector(2500.0, 0.0, 0.0), 1.f);
	AScrapPile* Near = S.AddPile(FVector(1500.0, 0.0, 0.0), 1.f);
	TestTrue(TEXT("There is room: the nearest pile"), Near && Robot.ChooseTarget() == Near);
	TestFalse(TEXT("The station is free for others"), Robot.GetService()->HasClaimed(&Station));
	Robot.SkipTarget(*Near);
	TestTrue(TEXT("No way to it: the next one"), Far && Robot.ChooseTarget() == Far);
	S.Robots.F.Tick(2.5f);
	TestTrue(TEXT("Later it looks for the way again"), Robot.ChooseTarget() == Near);
	Robot.GetCargo()->Add(RecyclingTags::Cargo_Scrap, 4.f);
	TestTrue(TEXT("Full: to the station"), Robot.ChooseTarget() == &Station);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerGrindsScrapTest, "TypicalShooter.ServiceRobots.Scavenger.Scrap.GrindsWhatFits", ShootingTest::Flags)
bool FScavengerGrindsScrapTest::RunTest(const FString& Parameters)
{
	const ScavengerScrapTest::FScrapScene S;
	AEnemyScavenger& Robot = S.Robots.AddScavenger(FVector::ZeroVector, 3.5f);
	const TWeakObjectPtr<AScrapPile> Pile = S.AddPile(FVector(300.0, 0.0, 0.0), 1.f);
	S.Robots.F.Tick(0.5f);
	TestFalse(TEXT("Too far away"), S.Robots.Use(Robot, EnemyTags::Ability_Shred));
	Robot.SetActorLocation(FVector(250.0, 0.0, Robot.GetActorLocation().Z));
	TestTrue(TEXT("Over it: grinds"), S.Robots.Use(Robot, EnemyTags::Ability_Shred));
	TestTrue(TEXT("Everybody sees it"), Robot.GetMeleeState() == EEnemyMeleeState::Shred);
	S.Robots.F.Tick(0.3f);
	TestEqual(TEXT("Not yet"), Robot.GetCargo()->GetAmount(), 3.5f);
	S.Robots.F.Tick(0.3f);
	TestTrue(TEXT("The tank is full"), Robot.GetCargo()->IsFull() && Robot.GetMeleeState() == EEnemyMeleeState::Idle);
	TestTrue(TEXT("The rest of the pile lies there"), Pile.IsValid() && FMath::IsNearlyEqual(Pile->GetAmount(), 0.5f));
	TestFalse(TEXT("A full one grinds nothing"), Robot.GetAbilities()->CanUse(EnemyTags::Ability_Shred, Pile.Get()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScavengerTankTest, "TypicalShooter.ServiceRobots.Scavenger.Scrap.TankShowsIt", ShootingTest::Flags)
bool FScavengerTankTest::RunTest(const FString& Parameters)
{
	using namespace RecyclingTags;
	const TArray<FCargoUnits> Held = {{Cargo_Scrap, 1.5f}, {Cargo_Bone, 1.f}};
	TestTrue(TEXT("Cells by what lies at their bottom"), Recycling::GetKindInCell(Held, 0) == Cargo_Scrap && Recycling::GetKindInCell(Held, 1) == Cargo_Scrap
		&& Recycling::GetKindInCell(Held, 2) == Cargo_Bone && !Recycling::GetKindInCell(Held, 3).IsValid());

	const ShootingTest::FWorldFixture F(true);
	AActor* Owner = F.World->SpawnActor<AActor>();
	UStaticMeshComponent* First = NewObject<UStaticMeshComponent>(Owner, TEXT("First"));
	UStaticMeshComponent* Second = NewObject<UStaticMeshComponent>(Owner, TEXT("Second"));
	UCargoComponent* Cargo = NewObject<UCargoComponent>(Owner);
	Cargo->Capacity = 2.f;
	UCargoCellsComponent* Cells = NewObject<UCargoCellsComponent>(Owner);
	Cells->Cells = {TEXT("First"), TEXT("Second")};
	UStaticMesh* Scrap = NewObject<UStaticMesh>();
	Cells->Meshes.Add(Cargo_Scrap, Scrap);
	for (UActorComponent* Part : TArray<UActorComponent*>{First, Second, Cargo, Cells})
	{
		Owner->AddInstanceComponent(Part);
		Part->RegisterComponent();
	}
	Cargo->Add(Cargo_Scrap, 1.f);
	TestTrue(TEXT("One cell is filled"), First->GetStaticMesh() == Scrap && !Second->GetStaticMesh());
	Cargo->TakeAll();
	TestNull(TEXT("Empty again"), First->GetStaticMesh().Get());
	return true;
}

#endif
