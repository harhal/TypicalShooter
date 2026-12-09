// Tests for ALevelLift in a bare world: rides with a standing pawn, calls from the other floor, gates (LevelStructures R2a).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/Rooms/LevelLift.h"

namespace LevelRoomsLiftTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ALevelLift* SpawnLift(UWorld& World)
	{
		const FTransform Transform(FVector::ZeroVector);
		ALevelLift* Lift = World.SpawnActorDeferred<ALevelLift>(ALevelLift::StaticClass(), Transform);
		Lift->SetOpenings(1 << 0, 1 << 3);
		Lift->FinishSpawning(Transform);
		return Lift;
	}

	/** A pawn standing on the platform. */
	FVector OnPlatform(const ALevelLift& Lift, const APawn& Pawn)
	{
		return FVector(50.f, -30.f, Lift.GetPlatformHeight() + Pawn.GetSimpleCollisionHalfHeight() + 1.f);
	}

	/** Ticks while Pawn rides on the platform (a default pawn is not carried by it). */
	void Ride(const ShootingTest::FWorldFixture& Fixture, const ALevelLift& Lift, APawn& Pawn, const float Seconds)
	{
		constexpr float Step = 1.f / 60.f;
		for (float Elapsed = 0.f; Elapsed < Seconds; Elapsed += Step)
		{
			Fixture.Tick(Step, Step);
			Pawn.SetActorLocation(OnPlatform(Lift, Pawn));
		}
	}

	/** A pawn standing in front of Floor's opening, outside the shaft. */
	FVector AtOpening(const ALevelLift& Lift, const int32 Floor, const APawn& Pawn)
	{
		const int32 Face = Floor == 0 ? 0 : 3;
		const FVector Out = FRotator(0.f, 60.f * Face, 0.f).Vector();
		return Out * (Lift.TileSize * 0.5f + 150.f) + FVector(0.f, 0.f, Floor * Lift.Rise + Pawn.GetSimpleCollisionHalfHeight() + 1.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsLiftRideTest, "TypicalShooter.LevelRooms.Lift.Ride", LevelRoomsLiftTest::Flags)
bool FLevelRoomsLiftRideTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsLiftTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelLift* Lift = SpawnLift(*Fixture.World);
	TestTrue(TEXT("Lifts replicate"), Lift->GetIsReplicated());
	Fixture.Tick(0.3f);
	TestEqual(TEXT("Rests at the lower floor"), Lift->GetRestingFloor(), 0);
	TestEqual(TEXT("Platform at the lower floor"), Lift->GetPlatformHeight(), 0.f, 1.f);
	TestFalse(TEXT("The lower gate is open"), Lift->IsGateBlocking(0));
	TestTrue(TEXT("The upper gate blocks the empty shaft"), Lift->IsGateBlocking(1));
	TestTrue(TEXT("A gate in the upper opening"), Lift->GetGate(1, 3)->IsCollisionEnabled() && Lift->GetGate(1, 3)->IsVisible());
	TestFalse(TEXT("No gate where there is no opening"), Lift->GetGate(1, 0)->IsCollisionEnabled() || Lift->GetGate(1, 0)->IsVisible());
	TestFalse(TEXT("The lower opening is passable"), Lift->GetGate(0, 0)->IsCollisionEnabled());

	APawn* Pawn = Fixture.World->SpawnActor<ADefaultPawn>(FVector(3000.f, 0.f, 100.f), FRotator::ZeroRotator);
	Pawn->SetActorLocation(OnPlatform(*Lift, *Pawn));
	Fixture.Tick(Lift->Delay * 0.5f);
	TestEqual(TEXT("Waits a moment before the ride"), Lift->GetRestingFloor(), 0);
	Fixture.Tick(Lift->Delay * 0.5f + 0.3f);
	TestEqual(TEXT("A standing pawn sends it up"), Lift->GetRestingFloor(), int32(INDEX_NONE));
	TestTrue(TEXT("Both gates shut during the ride"), Lift->IsGateBlocking(0) && Lift->IsGateBlocking(1));
	const float Halfway = Lift->GetPlatformHeight();
	TestTrue(TEXT("The platform rises"), Halfway > 1.f && Halfway < Lift->Rise - 1.f);

	Ride(Fixture, *Lift, *Pawn, Lift->TravelTime);
	TestEqual(TEXT("Arrives at the upper floor"), Lift->GetRestingFloor(), 1);
	TestEqual(TEXT("Platform at the upper floor"), Lift->GetPlatformHeight(), Lift->Rise, 1.f);
	TestFalse(TEXT("The upper gate opens"), Lift->IsGateBlocking(1));
	TestTrue(TEXT("The lower gate blocks the empty shaft"), Lift->IsGateBlocking(0) && Lift->GetGate(0, 0)->IsCollisionEnabled());
	TestFalse(TEXT("The upper opening is passable"), Lift->GetGate(1, 3)->IsCollisionEnabled());

	Ride(Fixture, *Lift, *Pawn, Lift->Delay * 2.f);
	TestEqual(TEXT("A rider has to step off before it goes again"), Lift->GetRestingFloor(), 1);

	Pawn->SetActorLocation(AtOpening(*Lift, 1, *Pawn));
	Fixture.Tick(Lift->Delay * 2.f);
	TestEqual(TEXT("Waiting at the floor it rests at changes nothing"), Lift->GetRestingFloor(), 1);

	Pawn->SetActorLocation(AtOpening(*Lift, 0, *Pawn));
	Fixture.Tick(0.3f);
	TestEqual(TEXT("A pawn at the other opening calls it"), Lift->GetRestingFloor(), int32(INDEX_NONE));
	Fixture.Tick(Lift->TravelTime);
	TestEqual(TEXT("Comes down"), Lift->GetRestingFloor(), 0);
	TestEqual(TEXT("Platform back at the lower floor"), Lift->GetPlatformHeight(), 0.f, 1.f);

	Pawn->SetActorLocation(FVector(0.f, 0.f, Lift->Rise * 0.5f));
	Fixture.Tick(Lift->Delay * 2.f);
	TestEqual(TEXT("A pawn in the shaft but off the platform sends nothing"), Lift->GetRestingFloor(), 0);
	return true;
}

#endif
