// The tie on a neck (TieParasite R5a-R6b) with the real blueprints: it watches like a snake, is drawn back past the head on the side away
// from the target, strikes in an arc that ends where it was aimed, the cloth only gets shorter for the hood; the worker under it is led by the collar.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/TieParasiteAnimInstance.h"
#include "Enemies/Types/TieStingComponent.h"
#include "Engine/SkeletalMesh.h"
#include "OfficeWorkers/OfficeWorkerAnimInstance.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteCobraTest
{
	constexpr int32 Joints = 8;

	/** An aggressive worker at the origin with the parasite on them and a player Yaw degrees to their right. */
	struct FHosted : TieParasiteTest::FScene
	{
		const AOfficeWorker* Worker = nullptr;
		const UTieParasiteAnimInstance* Anim = nullptr;

		FHosted(const double Distance, const double Yaw) : FScene(EnemyTypesTestContent::LoadTypeClass(TEXT("InfectedWorker")))
		{
			Parasite->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // nothing is drawn here
			Anim = Cast<UTieParasiteAnimInstance>(Parasite->GetMesh()->GetAnimInstance());
			Worker = Parasite->GetHost();
			if (Worker)
			{
				SpawnPlayer(Worker->GetActorLocation() * FVector(1.0, 1.0, 0.0) + Distance * (Worker->GetActorRotation() + FRotator(0.0, Yaw, 0.0)).Vector());
			}
		}

		bool IsReady() const { return Worker && Anim; }
		FVector Joint(const int32 Number) const { return Parasite->GetMesh()->GetBoneLocation(*FString::Printf(TEXT("tie_%02d"), Number)); }

		double GetClothLength() const
		{
			double Long = 0.0;
			for (int32 Number = 1; Number < Joints; ++Number)
			{
				Long += FVector::Dist(Joint(Number), Joint(Number + 1));
			}
			return Long;
		}

		/** The cloth has this shape now: the mesh has it and the clip calls for it. */
		bool HasShape(const TCHAR* Shape) const
		{
			return Parasite->GetMesh()->GetSkeletalMeshAsset()->FindMorphTarget(Shape) && Anim->GetCurveValue(Shape) > 0.9f;
		}

		bool Moves(const ETieMove Move, const float Seconds) const
		{
			return Until([this, Move] { return Anim->GetTieMove() == Move && Anim->GetTieWeight() >= 1.f; }, Seconds);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteCobraWatchesTest, "TypicalShooter.TieParasite.Cobra.Watches", ShootingTest::Flags)
bool FTieParasiteCobraWatchesTest::RunTest(const FString& Parameters)
{
	const TieParasiteCobraTest::FHosted S(1500.0, 40.0);
	if (!TestTrue(TEXT("The infected worker with its animation blueprint"), S.IsReady()))
	{
		return false;
	}
	TestTrue(TEXT("Watches whom it sees"), S.Moves(ETieMove::Watch, 3.f));
	S.F.Tick(1.f);
	const FVector Root = S.Parasite->GetSting()->GetComponentLocation();
	const FVector Tip = S.Joint(TieParasiteCobraTest::Joints) - Root;
	TestTrue(TEXT("Lifted before the worker, turned at the player"), (Tip.GetSafeNormal2D() | (S.Player->GetActorLocation() - Root).GetSafeNormal2D()) > 0.8 && Tip.Size2D() > 15.0);

	S.Player->SetActorLocation(Root + FVector(0.0, 0.0, -1000.0)); // under the floor
	TestTrue(TEXT("Nobody in sight: looks for them"), S.Moves(ETieMove::Search, 3.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteCobraStrikesTest, "TypicalShooter.TieParasite.Cobra.Strikes", ShootingTest::Flags)
bool FTieParasiteCobraStrikesTest::RunTest(const FString& Parameters)
{
	for (const double Yaw : {50.0, -50.0})
	{
		const double Distance = Yaw > 0.0 ? 420.0 : 260.0;
		const TieParasiteCobraTest::FHosted S(Distance, Yaw);
		if (!TestTrue(TEXT("The infected worker with its animation blueprint"), S.IsReady()))
		{
			return false;
		}
		S.Parasite->HostGait.TurnSpeed = 0.1f; // turned to the player, either side would do
		TestTrue(TEXT("Watches"), S.Moves(ETieMove::Watch, 3.f));
		const double Cloth = S.GetClothLength();
		double Longest = Cloth;
		double Shortest = Cloth;
		const auto Measure = [&]
		{
			Longest = FMath::Max(Longest, S.GetClothLength());
			Shortest = FMath::Min(Shortest, S.GetClothLength());
			return false;
		};
		TestTrue(TEXT("Is drawn back"), S.Moves(ETieMove::WindUp, 15.f));
		TestEqual(TEXT("Past the side of the head away from the player"), S.Anim->IsFromLeft(), Yaw > 0.0);
		S.Until(Measure, 0.7f);
		const FVector Head = S.Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetBoneLocation(TEXT("head"));
		const double Side = (S.Joint(TieParasiteCobraTest::Joints - 2) - Head) | S.Worker->GetActorRightVector();
		TestTrue(*FString::Printf(TEXT("The neck of the cobra stands beside the head: %.0f cm"), Side), Yaw > 0.0 ? Side < -8.0 : Side > 8.0);

		TestTrue(TEXT("The hood is open"), S.HasShape(TEXT("Hood3")));
		TestTrue(*FString::Printf(TEXT("The hood: %.1f of %.1f cm, as much shorter as it is wider"), S.GetClothLength(), Cloth), S.GetClothLength() < 0.8 * Cloth);

		TestTrue(TEXT("Darts out"), S.Moves(ETieMove::DartOut, 1.f));
		double Nearest = Distance;
		double Crest = 0.0;
		bool bSting = false;
		const UTieStingComponent& Sting = *S.Parasite->GetSting();
		S.Until([&]
		{
			Measure();
			const FVector Tip = S.Joint(TieParasiteCobraTest::Joints);
			Nearest = FMath::Min(Nearest, FVector::Dist(Tip, S.Player->GetActorLocation()));
			bSting |= S.HasShape(TEXT("Fold3"));
			if (Sting.GetReach() < 0.7f * Sting.GetStrikeLength())
			{
				Crest = FMath::Max(Crest, (Tip - Sting.GetComponentLocation()) | Sting.GetUpVector());
			}
			return S.Anim->GetTieMove() == ETieMove::DrawBack;
		}, 1.f);
		TestTrue(TEXT("The hood is shut into the sting"), bSting);
		TestTrue(*FString::Printf(TEXT("Comes from above: %.0f cm over the straight line"), Crest), Crest > 20.0);
		TestTrue(*FString::Printf(TEXT("Ends where it was aimed: %.0f cm away"), Nearest), Nearest < 25.0);
		S.Until(Measure, 0.3f);
		TestTrue(*FString::Printf(TEXT("The cloth is never stretched: %.1f to %.1f of %.1f cm"), Shortest, Longest, Cloth), Longest < 1.05 * Cloth);
		TestTrue(TEXT("Watches again"), S.Moves(ETieMove::Watch, 2.f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteCobraLedTest, "TypicalShooter.TieParasite.Cobra.LeadsTheWorker", ShootingTest::Flags)
bool FTieParasiteCobraLedTest::RunTest(const FString& Parameters)
{
	const TieParasiteCobraTest::FHosted S(1500.0, 0.0);
	if (!TestTrue(TEXT("The infected worker with its animation blueprint"), S.IsReady()))
	{
		return false;
	}
	const UOfficeWorkerAnimInstance* Walk = Cast<UOfficeWorkerAnimInstance>(S.Worker->GetPartMesh(EOfficeWorkerSlot::Body)->GetAnimInstance());
	TestTrue(TEXT("Led by the collar"), S.Until([&] { return Walk && Walk->IsLed() && Walk->IsWalking(); }, 5.f));
	S.Parasite->ClimbOff();
	S.F.Tick(0.1f);
	TestFalse(TEXT("Their own again"), Walk->IsLed());

	TieParasiteTest::FScene Loose;
	AOfficeWorker* Tired = Loose.SpawnWorker(FVector(300.0, 0.0, 0.0));
	TestTrue(TEXT("Sits down"), Loose.Parasite->ClimbOn(*Tired));
	TestFalse(TEXT("The tired one is not led yet"), Tired->IsLed());
	TestTrue(TEXT("The aggressive one is"), Loose.Until([Tired] { return Tired->IsLed(); }, 5.f));
	return true;
}

#endif
