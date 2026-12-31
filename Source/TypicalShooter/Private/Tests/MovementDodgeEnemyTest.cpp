// The dodge and enemies (ItemUpgrades R53): it stops at one, or goes through all of them if its item can, and never ends inside.

#include "Tests/MovementDodgeFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemAbilities/DodgePath.h"
#include "ItemBuild/ItemBuildTags.h"
#include "Tests/EnemiesTestFixture.h"

namespace MovementDodgeEnemyTest
{
	using namespace MovementDodgeTest;

	/** The dodge of 400 cm that goes through enemies. */
	FItem MakePhaseDash()
	{
		FItem Item = MakeDodge(400.f, 50.f);
		Item.Build.Traits.AddTag(ItemBuildTags::Item_Trait_PassesEnemies);
		return Item;
	}

	void AddWall(const ShootingTest::FWorldFixture& F, const double X)
	{
		AActor* Wall = F.World->SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
		Box->SetBoxExtent(FVector(10.f, 500.f, 300.f));
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Wall->SetRootComponent(Box);
		Box->RegisterComponent();
		Box->SetWorldLocation(FVector(X + 10.0, 0.0, 300.0));
	}

	/** Centres of two characters that touch. */
	double GetTouch(const FDodger& D, const ACharacter& Enemy)
	{
		return D.Character->GetSimpleCollisionRadius() + Enemy.GetSimpleCollisionRadius();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgePathTest, "TypicalShooter.Movement.Dodge.EnemyPathEndsInFreePlace", ItemBuildFixture::Flags)
bool FMovementDodgePathTest::RunTest(const FString& Parameters)
{
	using namespace DodgePath;
	const FVector Ahead = FVector::ForwardVector;
	const TOptional<FSpan> Middle = FindSpan(FVector(300.0, 0.0, 0.0), Ahead, 50.0, 180.0);
	TestTrue(TEXT("Through the middle: a whole width"), Middle && Middle->Enter == 250.0 && Middle->Exit == 350.0);
	const TOptional<FSpan> Side = FindSpan(FVector(300.0, 30.0, 0.0), Ahead, 50.0, 180.0);
	TestTrue(TEXT("At its side: less"), Side && Side->Enter == 260.0 && Side->Exit == 340.0);
	TestFalse(TEXT("Past it: none"), FindSpan(FVector(300.0, 50.0, 0.0), Ahead, 50.0, 180.0).IsSet());
	TestFalse(TEXT("Behind: none"), FindSpan(FVector(-300.0, 0.0, 0.0), Ahead, 50.0, 180.0).IsSet());
	TestFalse(TEXT("Above: none"), FindSpan(FVector(300.0, 0.0, 200.0), Ahead, 50.0, 180.0).IsSet());

	const TArray<FSpan> Two = { { 380.0, 480.0 }, { 300.0, 400.0 } };
	TestEqual(TEXT("Nobody: as far as it goes"), FindEnd({}, 400.0, 200.0), 400.0);
	TestEqual(TEXT("Behind everybody: as far as it goes"), FindEnd(Two, 600.0, 1000.0), 600.0);
	TestEqual(TEXT("Before everybody too"), FindEnd(Two, 200.0, 1000.0), 200.0);
	TestEqual(TEXT("Inside: behind the last of those who stand together"), FindEnd(Two, 350.0, 1000.0), 480.0);
	TestEqual(TEXT("No place behind them: before the first"), FindEnd(Two, 350.0, 450.0), 300.0);
	TestEqual(TEXT("A wall would stop it inside: before the first"), FindEnd(Two, 600.0, 450.0), 300.0);
	TestEqual(TEXT("Inside from the start with no place: nowhere"), FindEnd({ { -10.0, 80.0 } }, 50.0, 60.0), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeEnemyStopTest, "TypicalShooter.Movement.Dodge.EnemyStopsIt", ItemBuildFixture::Flags)
bool FMovementDodgeEnemyStopTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeEnemyTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F);
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(250.f, 25.f, 0.f), 180.f); // a little aside: no sliding round it
	F.Tick(0.5f);
	const FVector Moved = D.Dodge();
	TestTrue(FString::Printf(TEXT("The dash stops at the enemy (%s)"), *Moved.ToCompactString()), Moved.X > 130. && Moved.X < 250.);
	const TArray<FItemTrigger> Triggers = D.GetAbility()->GetEnemyTriggers();
	if (TestEqual(TEXT("One trigger"), Triggers.Num(), 1))
	{
		TestEqual(TEXT("... the collision"), Triggers[0].Kind, ItemTriggerTags::Item_Trigger_Dodge_Collision.GetTag());
		TestTrue(TEXT("... with the enemy"), Triggers[0].Target == Enemy);
		TestTrue(TEXT("... where the dash was going"), Triggers[0].Direction.Equals(FVector::ForwardVector, 0.01));
		TestTrue(TEXT("... at the point of the hit"), FVector::Dist2D(Triggers[0].Location, Enemy->GetActorLocation()) < GetTouch(D, *Enemy));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeEnemyPassTest, "TypicalShooter.Movement.Dodge.EnemyIsPassed", ItemBuildFixture::Flags)
bool FMovementDodgeEnemyPassTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeEnemyTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F);
	D.Put(MakePhaseDash());
	const AEnemyCharacter* First = EnemiesTest::SpawnEnemy(F, FVector(150.f, 0.f, 0.f), 180.f);
	const AEnemyCharacter* Second = EnemiesTest::SpawnEnemy(F, FVector(380.f, 0.f, 0.f), 180.f);
	F.Tick(0.5f);
	const FVector Stood = First->GetActorLocation();
	const FVector Moved = D.Dodge();
	TestTrue(FString::Printf(TEXT("It ends behind the second one, farther than 400 cm (%s)"), *Moved.ToCompactString()),
		Moved.X > 380. + GetTouch(D, *Second) - 5. && FMath::Abs(Moved.Y) < 10.);
	TestTrue(TEXT("Nobody is pushed"), First->GetActorLocation().Equals(Stood, 1.));
	const TArray<FItemTrigger> Triggers = D.GetAbility()->GetEnemyTriggers();
	if (TestEqual(TEXT("A trigger for each"), Triggers.Num(), 2))
	{
		TestTrue(TEXT("The first, then the second"), Triggers[0].Target == First && Triggers[1].Target == Second);
		TestEqual(TEXT("... of passing"), Triggers[0].Kind, ItemTriggerTags::Item_Trigger_Dodge_Pass.GetTag());
	}
	const double Before = D.Character->GetActorLocation().X;
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		D.Character->AddMovementInput(-FVector::ForwardVector);
		F.Tick(1.f / 60.f);
	}
	TestTrue(TEXT("After the dash the enemy is solid again"), Before - D.Character->GetActorLocation().X < 100. && D.Character->GetActorLocation().X > 380.);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeEnemyWallTest, "TypicalShooter.Movement.Dodge.EnemyAtAWallIsNotEntered", ItemBuildFixture::Flags)
bool FMovementDodgeEnemyWallTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeEnemyTest;
	const ShootingTest::FWorldFixture F(true);
	const FDodger D(F);
	D.Put(MakePhaseDash());
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(300.f, 0.f, 0.f), 180.f);
	AddWall(F, 350.);
	F.Tick(0.5f);
	const FVector Moved = D.Dodge();
	TestTrue(FString::Printf(TEXT("It ends before the enemy (%s)"), *Moved.ToCompactString()),
		Moved.X > 200. && Moved.X < 300. - GetTouch(D, *Enemy) + 5.);
	TestEqual(TEXT("Nobody was passed"), D.GetAbility()->GetEnemyTriggers().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeEnemySlopeTest, "TypicalShooter.Movement.Dodge.EnemyOnASlopeIsPassed", ItemBuildFixture::Flags)
bool FMovementDodgeEnemySlopeTest::RunTest(const FString& Parameters)
{
	using namespace MovementDodgeEnemyTest;
	const ShootingTest::FWorldFixture F(true);
	AActor* Slope = F.World->SpawnActor<AActor>();
	UBoxComponent* Box = NewObject<UBoxComponent>(Slope);
	Box->SetBoxExtent(FVector(1000.f, 500.f, 10.f));
	Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Slope->SetRootComponent(Box);
	Box->RegisterComponent();
	const FRotator Up(20.0, 0.0, 0.0);
	Box->SetWorldLocationAndRotation(FVector(100.0, 0.0, 0.0) + Up.RotateVector(FVector(1000.0, 0.0, -10.0)), Up); // rises from X = 100
	const FDodger D(F);
	D.Put(MakePhaseDash());
	const AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F, FVector(380.f, 0.f, 110.f), 180.f);
	F.Tick(0.5f);
	const FVector Moved = D.Dodge();
	TestTrue(FString::Printf(TEXT("A slope is no wall: it ends behind the enemy (%s)"), *Moved.ToCompactString()),
		Moved.X > Enemy->GetActorLocation().X + GetTouch(D, *Enemy) - 15. && Moved.Z > 80.);
	TestEqual(TEXT("... that it passed"), D.GetAbility()->GetEnemyTriggers().Num(), 1);
	return true;
}

#endif
