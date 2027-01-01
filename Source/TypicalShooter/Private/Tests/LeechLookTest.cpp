// The body of the leech in the hand-edited BP_Enemy_Leech (Docs/Features/LeechBody.md): what the player sees of its states, its
// lights and the blood in it, by the place of the bones and the materials; its clips last as long as the phases of its bite.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyLeechBiteAbility.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/LeechBodyComponent.h"
#include "Tests/EnemyBodyStateScenarios.h"
#include "Tests/LeechTestFixture.h"
#include "Tests/RockedEnemies.h"
#include "Tests/TestEnemies.h"

namespace LeechLookTest
{
	using RockedEnemies::Bone;

	constexpr const TCHAR* Type = TEXT("Leech");
	const TCHAR* const Claws[] = {TEXT("claw_f_l"), TEXT("claw_f_r"), TEXT("claw_m_l"), TEXT("claw_m_r"), TEXT("claw_b_l"), TEXT("claw_b_r")};

	double Height(const AEnemyCharacter& Leech, const TCHAR* Name = TEXT("body"))
	{
		return Bone(Leech, Name).GetLocation().Z - Bone(Leech, TEXT("root")).GetLocation().Z;
	}

	/** How far the needle is out of the head, cm. */
	double Needle(const AEnemyCharacter& Leech)
	{
		return FVector::Dist(Bone(Leech, TEXT("sting_02")).GetLocation(), Bone(Leech, TEXT("head")).GetLocation());
	}

	double ShellsApart(const AEnemyCharacter& Leech)
	{
		return FVector::Dist(Bone(Leech, TEXT("shell_l")).GetLocation(), Bone(Leech, TEXT("shell_r")).GetLocation());
	}

	float Scalar(const UMeshComponent& Mesh, const TCHAR* Parameter)
	{
		float Value = -1.f;
		Mesh.GetMaterial(0)->GetScalarParameterValue(FName(Parameter), Value);
		return Value;
	}

	float Glow(const AEnemyCharacter& Leech)
	{
		return Scalar(*Leech.GetMesh(), TEXT("EmissiveStrength"));
	}

	const UMeshComponent* FindBlood(const AEnemyCharacter& Leech)
	{
		return Cast<UMeshComponent>(Leech.FindComponentByTag(UMeshComponent::StaticClass(), TEXT("Blood")));
	}

	/** On its back: its legs are over its body. */
	bool LiesOnItsBack(const AEnemyCharacter& Leech)
	{
		return Height(Leech, TEXT("claw_m_l")) > Height(Leech) && Height(Leech, TEXT("claw_m_r")) > Height(Leech);
	}

	bool Until(const LeechTest::FScene& S, const ELeechBodyState State, const float Seconds)
	{
		return S.Until([&S, State] { return S.Leech->GetLeechBody()->GetState() == State; }, Seconds);
	}

	float ClipLength(const TCHAR* Name)
	{
		const UAnimSequenceBase* Clip = LoadObject<UAnimSequenceBase>(nullptr, *FString::Printf(TEXT("/Game/Enemies/Animations/Common/Common/Common/A_Leech_%s"), Name));
		return Clip ? Clip->GetPlayLength() : 0.f;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLookBiteTest, "TypicalShooter.Leech.Look.Bite", ShootingTest::Flags)
bool FLeechLookBiteTest::RunTest(const FString& Parameters)
{
	using namespace LeechLookTest;
	LeechTest::FScene S(EnemyTypesTestContent::LoadTypeClass(Type));
	if (!TestNotNull(TEXT("The blueprint"), S.Leech))
	{
		return false;
	}
	S.F.Tick(1.f);
	const double Stood = Height(*S.Leech);
	const double Hidden = Needle(*S.Leech);
	const float Calm = Glow(*S.Leech);
	TestTrue(FString::Printf(TEXT("Calm: its lights are on (%.1f)"), Calm), Calm > 0.f);

	const UEnemyLeechBiteAbility* Bite = TestEnemies::Ability<UEnemyLeechBiteAbility>(*S.Leech, EnemyTags::Ability_LeechBite);
	if (TestNotNull(TEXT("It bites"), Bite))
	{
		TestEqual(TEXT("It crouches as long as it winds up"), ClipLength(TEXT("Crouch")), Bite->WindUpTime, 0.02f);
		TestEqual(TEXT("It sucks as long as it holds on"), ClipLength(TEXT("Hold")), Bite->HoldTime, 0.02f);
	}
	S.SpawnPlayer(FVector(250.0, 0.0, 0.0));
	S.Shoot(1.f);
	if (!TestTrue(TEXT("Shot, it goes for the player"), Until(S, ELeechBodyState::Crouch, 5.f)))
	{
		return false;
	}
	S.F.Tick(0.5f);
	TestTrue(FString::Printf(TEXT("It crouches (%.1f of %.1f cm)"), Height(*S.Leech), Stood), Height(*S.Leech) < Stood - 2.0);
	TestTrue(FString::Printf(TEXT("... and lights up (%.1f, was %.1f)"), Glow(*S.Leech), Calm), Glow(*S.Leech) > 2.f * Calm);
	if (TestTrue(TEXT("It catches the player"), Until(S, ELeechBodyState::Hold, 2.f)))
	{
		double Longest = 0.0;
		for (float Time = 0.f; Time < 1.1f; Time += RockedEnemies::Frame)
		{
			S.F.Tick(RockedEnemies::Frame);
			Longest = FMath::Max(Longest, Needle(*S.Leech));
		}
		TestTrue(FString::Printf(TEXT("Holding on, it puts its needle out (%.1f, was %.1f cm)"), Longest, Hidden), Longest > Hidden + 4.0);
	}
	TestTrue(TEXT("It lets go"), Until(S, ELeechBodyState::Calm, 2.f));
	S.F.Tick(1.f);
	TestTrue(FString::Printf(TEXT("Its needle is in again (%.1f cm)"), Needle(*S.Leech)), FMath::Abs(Needle(*S.Leech) - Hidden) < 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLookDrinkTest, "TypicalShooter.Leech.Look.DrinksWithItsMouthInTheBlood", ShootingTest::Flags)
bool FLeechLookDrinkTest::RunTest(const FString& Parameters)
{
	using namespace LeechLookTest;
	LeechTest::FScene S(EnemyTypesTestContent::LoadTypeClass(Type));
	const UBloodRules* GameRules = S.Scope.Before.LoadSynchronous();
	if (!TestNotNull(TEXT("The blueprint"), S.Leech) || !TestNotNull(TEXT("The game's rules of blood"), GameRules))
	{
		return false;
	}
	S.Scope.Rules->PuddleClass = GameRules->PuddleClass;
	S.Blood().Spill(FVector(300.0, 0.0, 50.0), 0.5f);
	if (!TestTrue(TEXT("It gets to half a puddle and drinks"), Until(S, ELeechBodyState::Drink, 15.f)))
	{
		return false;
	}
	S.F.Tick(0.7f);
	const TArray<ABloodPuddle*> Puddles = S.Blood().GetPuddles();
	if (TestEqual(TEXT("The blood is still there"), Puddles.Num(), 1))
	{
		const double Off = FVector::Dist2D(S.Leech->GetMesh()->GetSocketLocation(TEXT("sting_02")), Puddles[0]->GetActorLocation());
		const double Radius = Puddles[0]->FindComponentByClass<UStaticMeshComponent>()->Bounds.BoxExtent.X;
		TestTrue(FString::Printf(TEXT("Its needle is in the blood (%.0f cm from the middle of %.0f)"), Off, Radius), Off < Radius);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLookStunTest, "TypicalShooter.Leech.Look.StaggerAndStun", ShootingTest::Flags)
bool FLeechLookStunTest::RunTest(const FString& Parameters)
{
	using namespace LeechLookTest;
	const LeechTest::FScene S(EnemyTypesTestContent::LoadTypeClass(Type));
	S.F.Tick(1.f);
	const double Stood = Height(*S.Leech);
	const float Calm = Glow(*S.Leech);
	S.Leech->GetStagger()->Stagger(0.6f);
	double Farthest = 0.0;
	for (int32 Step = 0; Step < 30; ++Step)
	{
		S.F.Tick(RockedEnemies::Frame);
		Farthest = FMath::Max(Farthest, FMath::Abs(Height(*S.Leech) - Stood));
	}
	TestTrue(FString::Printf(TEXT("Staggered: it sways (%.1f cm)"), Farthest), Farthest > 1.0);
	TestFalse(TEXT("... on its feet"), LiesOnItsBack(*S.Leech));
	TestTrue(TEXT("It gets over it"), Until(S, ELeechBodyState::Calm, 2.f));

	S.Leech->GetStagger()->Stun(2.f);
	S.F.Tick(1.2f);
	TestTrue(TEXT("Stunned: on its back"), LiesOnItsBack(*S.Leech));
	TestTrue(FString::Printf(TEXT("... its lights nearly out (%.1f, was %.1f)"), Glow(*S.Leech), Calm), Glow(*S.Leech) < 0.5f * Calm);
	TestTrue(TEXT("It comes to"), Until(S, ELeechBodyState::Calm, 3.f));
	S.F.Tick(1.f);
	TestFalse(TEXT("... and is on its feet"), LiesOnItsBack(*S.Leech));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLookBloodTest, "TypicalShooter.Leech.Look.Blood", ShootingTest::Flags)
bool FLeechLookBloodTest::RunTest(const FString& Parameters)
{
	using namespace LeechLookTest;
	const LeechTest::FScene S(EnemyTypesTestContent::LoadTypeClass(Type));
	S.F.Tick(1.f);
	const UMeshComponent* Blood = FindBlood(*S.Leech);
	if (!TestNotNull(TEXT("The blood behind the glass"), Blood))
	{
		return false;
	}
	for (const USkeletalMeshComponent* Part : TInlineComponentArray<USkeletalMeshComponent*>(S.Leech))
	{
		TestTrue(FString::Printf(TEXT("%s is cut by the materialization circle"), *Part->GetName()), Scalar(*Part, TEXT("MaterializeCell")) > 0.f);
	}
	const double Lean = ShellsApart(*S.Leech);
	TestTrue(TEXT("Empty: no blood is seen"), Scalar(*Blood, TEXT("Fill")) < 0.05f);
	UBloodTankComponent* Tank = S.Leech->GetTank();
	Tank->Add(0.5f * Tank->Capacity);
	S.F.Tick(2.f);
	TestEqual(TEXT("Half full: half of the glass"), Scalar(*Blood, TEXT("Fill")), 0.5f, 0.05f);
	Tank->Add(Tank->Capacity);
	S.F.Tick(2.f);
	TestEqual(TEXT("Full: all of it"), Scalar(*Blood, TEXT("Fill")), 1.f, 0.05f);
	TestTrue(FString::Printf(TEXT("... and its sides are blown out (%.1f, were %.1f cm)"), ShellsApart(*S.Leech), Lean), ShellsApart(*S.Leech) > Lean + 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLookMovesTest, "TypicalShooter.Leech.Look.MovesAndRocks", ShootingTest::Flags)
bool FLeechLookMovesTest::RunTest(const FString& Parameters)
{
	using namespace LeechLookTest;
	{
		const ShootingTest::FWorldFixture F(true);
		AEnemyLeech* Leech = RockedEnemies::Spawn<AEnemyLeech>(F, Type);
		F.Tick(0.5f);
		const auto Travel = [&F, Leech](const float Speed)
		{
			double Least = MAX_dbl;
			double Most = -MAX_dbl;
			for (float Time = 0.f; Time < 1.f; Time += RockedEnemies::Frame)
			{
				Leech->GetCharacterMovement()->Velocity = FVector(Speed, 0.0, 0.0);
				F.Tick(RockedEnemies::Frame, RockedEnemies::Frame);
				if (Time > 0.5f)
				{
					Least = FMath::Min(Least, Bone(*Leech, TEXT("claw_f_l")).GetLocation().X);
					Most = FMath::Max(Most, Bone(*Leech, TEXT("claw_f_l")).GetLocation().X);
				}
			}
			return Most - Least;
		};
		const double Stands = Travel(0.f);
		const double Walks = Travel(Leech->GetCharacterMovement()->MaxWalkSpeed);
		TestTrue(FString::Printf(TEXT("It stands on its claws (%.1f cm) and steps when it goes (%.1f cm)"), Stands, Walks), Stands < 1.0 && Walks > 5.0);
	}
	const RockedEnemies::TRocked<AEnemyCharacter> Rocked(Type, TEXT("body"), FVector(-1.0, 0.0, 0.0), 5.f);
	const double Turned = Rocked.Peak(0.3f);
	TestTrue(FString::Printf(TEXT("A hit rocks it (%.1f deg)"), Turned), Turned > 1.0 && Turned < 12.0);
	for (const TCHAR* Claw : Claws)
	{
		TestTrue(FString::Printf(TEXT("... %s stays (%.2f cm)"), Claw, Rocked.Moved(Claw).Size()), Rocked.Moved(Claw).Size() < 0.5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLeechLookReplicatesTest, "TypicalShooter.Leech.Look.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FLeechLookReplicatesTest::RunTest(const FString& Parameters)
{
	using namespace LeechLookTest;
	const auto Leech = [](AEnemyCharacter& Enemy) -> AEnemyLeech& { return *CastChecked<AEnemyLeech>(&Enemy); };
	return EnemyBodyStateScenarios::TestShown(*this, EnemyTypesTestContent::LoadTypeClass(Type),
	{
		{TEXT("a full tank"), [Leech](AEnemyCharacter& Enemy) { Leech(Enemy).GetTank()->Add(Leech(Enemy).GetTank()->Capacity); },
			[](const AEnemyCharacter& Copy) { return FindBlood(Copy) && Scalar(*FindBlood(Copy), TEXT("Fill")) > 0.9f; }},
		{TEXT("the stun: on its back"), [](AEnemyCharacter& Enemy) { Enemy.GetStagger()->Stun(3.f); },
			[](const AEnemyCharacter& Copy) { return LiesOnItsBack(Copy); }},
	});
}

#endif
