// Tests of the centaur boss's animation, ABP_Centaur (BossCentaur R21, R34), by the place of the bones: every step of an attack is
// told to it and shown for as long as the attack gives it, the bucket is seen where its collider is, a client sees the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushableComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/RockedEnemies.h"

namespace EnemiesCentaurAnimationTest
{
	using RockedEnemies::Bone;
	using RockedEnemies::Frame;
	using EAct = EEnemyCentaurAct;

	double HeightOf(const AEnemyCharacter& Boss, const TCHAR* Name)
	{
		return Bone(Boss, Name).GetLocation().Z;
	}

	/** Calm at the origin, nobody leads it. */
	AEnemyCentaur* Spawn(const ShootingTest::FWorldFixture& F)
	{
		AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
		F.Tick(0.6f, Frame);
		return Boss;
	}

	void Show(const ShootingTest::FWorldFixture& F, AEnemyCentaur& Boss, const EAct Act, const float Duration, const EEnemyCentaurBucket Bucket)
	{
		Boss.MoveBucket(Bucket);
		Boss.SetAct(Act, Duration);
		F.Tick(Duration, Frame);
	}

	/** The acts of one use of Ability against a player this far. */
	TArray<EAct> ActsOf(const FGameplayTag Ability, const double Distance)
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
		Boss->GetCharacterMovement()->bRunPhysicsWithNoController = true;
		ACharacter* Player = CentaurTest::SpawnPlayer(F, FVector(Distance, 0.0, 0.0));
		F.Tick(0.3f);
		TArray<EAct> Acts;
		Boss->GetAbilities()->Use(Ability, Player);
		for (float Time = 0.f; Time < 12.f; Time += Frame)
		{
			if (Acts.IsEmpty() || Acts.Last() != Boss->GetAct())
			{
				Acts.Add(Boss->GetAct());
			}
			if (!Boss->GetAbilities()->IsUsing(Ability))
			{
				break;
			}
			F.Tick(Frame, Frame);
		}
		return Acts;
	}

	/** How far a hoof travels within a second at Speed: X along the body, Y up. */
	FVector2D HoofTravel(const ShootingTest::FWorldFixture& F, AEnemyCentaur& Boss, const float Speed)
	{
		FBox2D Way(ForceInit);
		for (float Time = 0.f; Time < 1.4f; Time += Frame)
		{
			Boss.GetCharacterMovement()->Velocity = FVector(Speed, 0.0, 0.0);
			F.Tick(Frame, Frame);
			const FVector Hoof = Bone(Boss, TEXT("FrontHoof_R")).GetLocation();
			if (Time >= 0.4f) // blended over
			{
				Way += FVector2D(Hoof.X, Hoof.Z);
			}
		}
		return Way.GetSize();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurActsTest, "TypicalShooter.Enemies.Centaur.Animation.ToldEveryStep", ShootingTest::Flags)
bool FEnemiesCentaurActsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurAnimationTest;
	const TArray<EAct> Slam = ActsOf(EnemyTags::Ability_Slam, 300.0);
	TestTrue(TEXT("The slam: swings and strikes in turn, then nothing"), Slam.Num() > 4 && Slam.Num() % 2 == 1 && Slam.Last() == EAct::None);
	for (int32 Index = 0; Index + 1 < Slam.Num(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("... step %d"), Index), Slam[Index] == (Index % 2 ? EAct::Strike : EAct::Swing));
	}
	TestTrue(TEXT("The rockets: braces, fires, done"), ActsOf(EnemyTags::Ability_Rockets, 1500.0) == TArray<EAct>({EAct::Brace, EAct::Salvo, EAct::None}));
	TestTrue(TEXT("The ram: paws, gallops, brakes, done"), ActsOf(EnemyTags::Ability_Ram, 1200.0) == TArray<EAct>({EAct::Paw, EAct::Gallop, EAct::Brake, EAct::None}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurPosesTest, "TypicalShooter.Enemies.Centaur.Animation.ShowsEveryStep", ShootingTest::Flags)
bool FEnemiesCentaurPosesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = Spawn(F);
	const double Guard = HeightOf(*Boss, TEXT("Bucket"));
	const double Stands = HeightOf(*Boss, TEXT("Body"));
	const FVector Middle = Bone(*Boss, TEXT("Bucket")).InverseTransformPosition(Boss->GetBucket()->GetRelativeLocation());
	const auto ColliderIsThere = [&](const TCHAR* When)
	{
		const double Off = FVector::Dist(Bone(*Boss, TEXT("Bucket")).TransformPosition(Middle), Boss->GetBucket()->GetRelativeLocation());
		TestTrue(FString::Printf(TEXT("%s: the bucket is seen where shots meet it (%.0f cm off)"), When, Off), Off < 35.0);
	};

	Show(F, *Boss, EAct::Swing, 0.9f, EEnemyCentaurBucket::Overhead);
	const double Over = HeightOf(*Boss, TEXT("Bucket"));
	TestTrue(FString::Printf(TEXT("The swing: over the head (%.0f, on guard %.0f)"), Over, Guard), Over > HeightOf(*Boss, TEXT("Head")) + 40.0);
	ColliderIsThere(TEXT("Over the head"));
	Show(F, *Boss, EAct::Strike, 0.f, EEnemyCentaurBucket::Floor);
	F.Tick(0.25f, Frame);
	const double Down = HeightOf(*Boss, TEXT("Bucket"));
	TestTrue(FString::Printf(TEXT("The strike: down at once (%.0f)"), Down), Down < Guard - 30.0);
	F.Tick(2.f, Frame);
	TestTrue(TEXT("... and it lies there"), FMath::Abs(HeightOf(*Boss, TEXT("Bucket")) - Down) < 25.0);
	ColliderIsThere(TEXT("On the floor"));
	Show(F, *Boss, EAct::None, 0.f, EEnemyCentaurBucket::Guard);
	F.Tick(1.f, Frame);
	TestTrue(TEXT("On guard again"), FMath::Abs(HeightOf(*Boss, TEXT("Bucket")) - Guard) < 8.0);

	const FVector LauncherUp = Bone(*Boss, TEXT("LauncherBase")).GetUnitAxis(EAxis::Y);
	Show(F, *Boss, EAct::Brace, 0.8f, EEnemyCentaurBucket::Floor);
	const double Turned = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(LauncherUp | Bone(*Boss, TEXT("LauncherBase")).GetUnitAxis(EAxis::Y), -1.0, 1.0)));
	TestTrue(FString::Printf(TEXT("Braced: the launcher turned up (%.0f degrees)"), Turned), Turned > 50.0);
	TestTrue(TEXT("... crouched"), HeightOf(*Boss, TEXT("Body")) < Stands - 10.0);
	Boss->SetAct(EAct::None);
	Boss->MoveBucket(EEnemyCentaurBucket::Guard);
	F.Tick(1.2f, Frame);
	TestTrue(TEXT("It stands again"), FMath::Abs(HeightOf(*Boss, TEXT("Body")) - Stands) < 5.0);

	Show(F, *Boss, EAct::Swing, 0.9f, EEnemyCentaurBucket::Overhead);
	Boss->SetAct(EAct::None);
	Boss->MoveBucket(EEnemyCentaurBucket::Guard);
	F.Tick(1.f, Frame);
	Boss->MoveBucket(EEnemyCentaurBucket::Overhead);
	Boss->SetAct(EAct::Swing, 1.8f);
	F.Tick(0.9f, Frame);
	TestTrue(TEXT("A longer swing goes up slower"), HeightOf(*Boss, TEXT("Bucket")) < Over - 30.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurStunPoseTest, "TypicalShooter.Enemies.Centaur.Animation.SlumpsStunned", ShootingTest::Flags)
bool FEnemiesCentaurStunPoseTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = Spawn(F);
	const double Guard = HeightOf(*Boss, TEXT("Bucket"));
	const double Head = HeightOf(*Boss, TEXT("Head"));
	TestTrue(TEXT("Stunned"), Boss->GetPushable()->StunAtOnce());
	F.Tick(2.f, Frame);
	TestTrue(TEXT("The bucket is on the floor"), HeightOf(*Boss, TEXT("Bucket")) < Guard - 30.0);
	TestTrue(TEXT("The head hangs"), HeightOf(*Boss, TEXT("Head")) < Head - 15.0);
	F.Tick(Boss->GetPushable()->Settings.StunDuration - 2.f + 1.5f, Frame);
	TestFalse(TEXT("Over"), Boss->IsStaggered());
	TestTrue(TEXT("It took the bucket up"), FMath::Abs(HeightOf(*Boss, TEXT("Bucket")) - Guard) < 8.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurMovesTest, "TypicalShooter.Enemies.Centaur.Animation.WalksAndGallops", ShootingTest::Flags)
bool FEnemiesCentaurMovesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurAnimationTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = Spawn(F);
	const FVector2D Stand = HoofTravel(F, *Boss, 0.f);
	const FVector2D Walk = HoofTravel(F, *Boss, Boss->GetCharacterMovement()->MaxWalkSpeed);
	const FVector2D Gallop = HoofTravel(F, *Boss, 1400.f);
	TestTrue(FString::Printf(TEXT("Stands on its hooves (%.1f cm)"), Stand.X), Stand.Size() < 3.0);
	TestTrue(FString::Printf(TEXT("Walks (%.0f cm a step)"), Walk.X), Walk.X > 50.0);
	TestTrue(FString::Printf(TEXT("Gallops: the hooves go higher (%.0f, walking %.0f cm)"), Gallop.Y, Walk.Y), Gallop.Y > Walk.Y + 15.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurAnimationNetTest, "TypicalShooter.Enemies.Centaur.Animation.SeenByClients",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesCentaurAnimationNetTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurAnimationTest;
	const auto Boss = [](AEnemyCharacter& Enemy) -> AEnemyCentaur& { return *CastChecked<AEnemyCentaur>(&Enemy); };
	return EnemyBodyStateScenarios::TestShown(*this, CentaurTest::LoadBossClass(),
	{
		{TEXT("the swing: the bucket over the head"), [Boss](AEnemyCharacter& Enemy) { Boss(Enemy).SetAct(EAct::Swing, 0.9f); },
			[](const AEnemyCharacter& Copy) { return HeightOf(Copy, TEXT("Bucket")) > HeightOf(Copy, TEXT("Head")) + 40.0; }},
		{TEXT("the strike: the bucket on the floor"), [Boss](AEnemyCharacter& Enemy) { Boss(Enemy).SetAct(EAct::Strike); },
			[](const AEnemyCharacter& Copy) { return HeightOf(Copy, TEXT("Bucket")) < 0.0; }},
	});
}

#endif
