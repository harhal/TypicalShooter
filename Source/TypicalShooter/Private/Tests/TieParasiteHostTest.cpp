// The tie parasite on a worker's neck (TieParasite R4-R8) without its tree.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "OfficeWorkers/OfficeWorkerDriveComponent.h"
#include "Tests/TieParasiteTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteInfectionTest, "TypicalShooter.TieParasite.Host.Infection", ShootingTest::Flags)
bool FTieParasiteInfectionTest::RunTest(const FString& Parameters)
{
	TieParasiteTest::FScene S;
	AOfficeWorker* Worker = S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	S.SpawnPlayer(FVector(400.0, 1500.0, 0.0));
	TestTrue(TEXT("Loose: no stage"), S.Parasite->GetHostStage() == ETieHostStage::None);
	TestTrue(TEXT("Sits down"), S.Parasite->ClimbOn(*Worker));
	TestTrue(TEXT("The implant of the worker glows"), Worker->IsNeckGlowing());
	TestTrue(TEXT("The worker is tired at first"), S.Parasite->GetHostStage() == ETieHostStage::Tired);
	TestTrue(TEXT("On a neck it is after the player"), S.Parasite->ChooseTarget() == S.Player);
	const FVector Start = Worker->GetActorLocation();
	const auto Drive = [&S] { S.Parasite->DriveHostTo(*S.Player); S.F.Tick(0.1f); };
	S.F.Tick(0.4f);
	Drive();
	S.F.Tick(0.2f);
	TestTrue(TEXT("Then stimulated"), S.Parasite->GetHostStage() == ETieHostStage::Stimulated);
	Drive();
	TestTrue(TEXT("Stands until it is aggressive"), Worker->GetActorLocation().Equals(Start, 1.0));
	S.F.Tick(0.9f);
	TestTrue(TEXT("Aggressive"), S.Parasite->GetHostStage() == ETieHostStage::Aggressive);

	S.Parasite->DriveHostTo(*S.Player);
	S.F.Tick(2.f);
	const double Walked = FVector::Dist2D(Worker->GetActorLocation(), Start);
	TestEqual(TEXT("Walks slowly to the player"), Walked, 300.0, 15.0);
	TestTrue(TEXT("Towards them"), Worker->GetActorLocation().Y > Start.Y + 250.0);
	TestEqual(TEXT("On the floor"), Worker->GetActorLocation().Z, Start.Z, 3.0);
	TestEqual(TEXT("The parasite rides along"), FVector::Dist2D(S.Parasite->GetActorLocation(), Worker->GetActorLocation()), 0.0, 40.0);
	S.Parasite->StopHost();
	const FVector Stood = Worker->GetActorLocation();
	S.F.Tick(0.5f);
	TestTrue(TEXT("Stands when told"), Worker->GetActorLocation().Equals(Stood, 1.0));
	S.Parasite->DriveHostTo(*S.Player);
	S.F.Tick(12.f);
	TestEqual(TEXT("Stops short of the player"), FVector::Dist2D(Worker->GetActorLocation(), S.Player->GetActorLocation()), 200.0, 15.0);

	S.Parasite->ClimbOff();
	TestTrue(TEXT("Off: no stage"), S.Parasite->GetHostStage() == ETieHostStage::None);
	TestFalse(TEXT("The implant is matt again"), Worker->IsNeckGlowing());
	TestFalse(TEXT("The worker is their own again"), UOfficeWorkerDriveComponent::IsDriven(*Worker));
	TestTrue(TEXT("It lies next to them"), S.Parasite->GetActorEnableCollision()
		&& FVector::Dist2D(S.Parasite->GetActorLocation(), Worker->GetActorLocation()) > Worker->GetSimpleCollisionRadius());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteHostWalksOnTest, "TypicalShooter.TieParasite.Host.GoneParasiteFreesTheWorker", ShootingTest::Flags)
bool FTieParasiteHostWalksOnTest::RunTest(const FString& Parameters)
{
	const TieParasiteTest::FScene S;
	AOfficeWorker* Worker = S.SpawnWorker(FVector(400.0, 0.0, 0.0));
	AOfficeWorker* Other = S.SpawnWorker(FVector(800.0, 0.0, 0.0));
	S.Parasite->ClimbOn(*Worker);
	Worker->Destroy();
	TestNull(TEXT("The worker is gone: it sits on nobody"), S.Parasite->GetHost());
	TestTrue(TEXT("And is still there"), IsValid(S.Parasite) && S.Parasite->GetActorEnableCollision());
	TestTrue(TEXT("It gets on the next one"), S.Parasite->ClimbOn(*Other));
	S.Parasite->Destroy();
	TestFalse(TEXT("The parasite is gone: the worker is free"), UOfficeWorkerDriveComponent::IsDriven(*Other) || Other->IsNeckGlowing());
	return true;
}

#endif
