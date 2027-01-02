// Content tests for the bosses with the key card (BossArena R7a-R7d): every boss of the run and of its chapters wears it in front,
// on a bone, and it falls clear of what is left of him; the last blast of EX-17 tears it off.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EnemiesCentaurDeathFixture.h"
#include "KeyCardBossTestFixture.h"
#include "RunContentTestFixture.h"
#include "Story/StoryChapter.h"

namespace KeyCardBossesTest
{
	TSet<UClass*> FindBosses(const URunDefinition& Run)
	{
		TSet<UClass*> Bosses;
		for (const FRunLevel& Level : Run.Levels)
		{
			Bosses.Add(Level.BossClass.LoadSynchronous());
		}
		for (const UStoryChapter* Chapter : Run.Chapters)
		{
			if (Chapter && !Chapter->BossClass.IsNull())
			{
				Bosses.Add(Chapter->BossClass.LoadSynchronous());
			}
		}
		Bosses.Remove(nullptr);
		return Bosses;
	}

	/** Facing +X at the origin of a wide floor. */
	AEnemyCharacter* SpawnBoss(const ShootingTest::FWorldFixture& F, UClass* Class)
	{
		EnemiesTest::SpawnFloor(F);
		const FTransform Transform(FVector(0.0, 0.0, Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() * Class->GetDefaultObject<AActor>()->GetActorScale3D().Z + 2.0));
		AEnemyCharacter* Boss = F.World->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Boss->AutoPossessAI = EAutoPossessAI::Disabled;
		Boss->FinishSpawning(Transform);
		EnemiesTest::WaitUntilAppeared(F);
		return Boss;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardBossesWearTest, "TypicalShooter.KeyCard.Bosses.WearIt", ShootingTest::Flags)
bool FKeyCardBossesWearTest::RunTest(const FString& Parameters)
{
	using EState = ELevelKeyCardState;
	const URunDefinition* Run = RunContentTest::LoadRun();
	const TSet<UClass*> Bosses = Run ? KeyCardBossesTest::FindBosses(*Run) : TSet<UClass*>();
	TestFalse(TEXT("The run has bosses"), Bosses.IsEmpty());
	for (UClass* Class : Bosses)
	{
		ShootingTest::FWorldFixture Fixture(true);
		AEnemyCharacter* Boss = KeyCardBossesTest::SpawnBoss(Fixture, Class);
		const FString What = Class->GetName() + TEXT(": ");
		const ALevelKeyCard* Card = KeyCardTest::Hang(*Boss, KeyCardTest::MakeArena(FVector::ZeroVector, FVector(-1000.0, 0.0, 0.0)));
		if (!TestNotNull(What + TEXT("wears the card"), Card))
		{
			continue;
		}
		const UKeyCardMountComponent* Mount = Boss->FindComponentByClass<UKeyCardMountComponent>();
		TestTrue(What + TEXT("on a bone of his body"), Mount->GetAttachParent() == Boss->GetMesh() && Boss->GetMesh()->DoesSocketExist(Mount->GetAttachSocketName()));
		TestTrue(What + TEXT("in front of him, facing ahead"), Mount->GetComponentLocation().X > Boss->GetActorLocation().X && Mount->GetForwardVector().X > 0.8);
		TestTrue(What + TEXT("seen in the fight"), Card->GetCardState() == EState::OnBoss && !Card->IsHidden());

		const double From = Fixture.World->GetTimeSeconds();
		Boss->GetHealth()->Lose(Boss->GetHealth()->GetMaxHealth());
		while (Card->GetCardState() != EState::Lying && Fixture.World->GetTimeSeconds() - From < 10.0)
		{
			Fixture.Tick(0.1f);
		}
		TestTrue(What + TEXT("dead: it lies there, seen"), Card->GetCardState() == EState::Lying && !Card->IsHidden());
		const TArray<FVector> Remains = IsValid(Boss) ? Boss->GetDeath()->FindRemainsPlaces() : TArray<FVector>();
		TestTrue(What + TEXT("clear of what is left of him"), KeyCardLanding::IsClear(Card->Landing, Card->GetActorLocation(), Remains));
		TestTrue(What + TEXT("where his blueprint throws it"), FVector::Dist2D(Card->GetActorLocation(), FVector(Mount->FallsTo, 0.0)) < 30.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardBossesCentaurTest, "TypicalShooter.KeyCard.Bosses.LastBlastTearsItOff", ShootingTest::Flags)
bool FKeyCardBossesCentaurTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	AEnemyCentaur* Boss = Cast<AEnemyCentaur>(KeyCardBossesTest::SpawnBoss(Fixture, CentaurTest::LoadBossClass()));
	const ALevelKeyCard* Card = Boss ? KeyCardTest::Hang(*Boss, KeyCardTest::MakeArena(FVector::ZeroVector, FVector(-1000.0, 0.0, 0.0))) : nullptr;
	if (!TestNotNull(TEXT("The centaur with the card"), Card))
	{
		return false;
	}
	const FVector Chest = Card->GetActorLocation();
	Boss->GetHealth()->Lose(Boss->GetHealth()->GetMaxHealth());
	for (int32 Step = 0; Step < 30 && !Boss->GetDeath()->IsDown(); ++Step)
	{
		Fixture.Tick(0.01f); // led by nobody he hangs a little over the floor
	}
	Fixture.Tick(0.05f);
	const TArray<CentaurDeathTest::FBlast> Blasts = CentaurDeathTest::FindBlasts(*Boss);
	if (!TestFalse(TEXT("Blasts"), Blasts.IsEmpty()))
	{
		return false;
	}
	const float Last = Blasts.Last().Time;
	AddInfo(FString::Printf(TEXT("The last blast comes %.2f s after his death"), Last));
	Fixture.Tick(Last - 0.2f);
	TestTrue(TEXT("Before the last blast it is still on him"), Card->GetCardState() == ELevelKeyCardState::OnBoss);
	Fixture.Tick(0.3f);
	TestTrue(TEXT("The last blast tears it off"), Card->GetCardState() == ELevelKeyCardState::Falling);
	TestTrue(TEXT("... from his body"), Card->GetActorLocation().Z > 60.0 && FVector::Dist(Card->GetActorLocation(), Chest) < 250.0);
	return true;
}

#endif
