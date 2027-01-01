// Every enemy type goes through the materialization circle (Docs/Features/Materialization.md R3, R7, R12, R15): its body is cut and is a
// hologram until the circle is at the top, a part that cannot be cut comes and goes as a whole, and afterwards all is as it was.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SkeletalMeshComponent.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/MaterializationLook.h"

namespace MaterializationEnemiesTest
{
	using namespace MaterializationLook;

	const TCHAR* Centaur = TEXT("/Game/Enemies/Blueprints/Tier1/Common/Common/BP_Boss_Centaur.BP_Boss_Centaur_C");

	TArray<UClass*> LoadClasses()
	{
		TArray<UClass*> Classes = {EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer), EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger),
			LoadClass<AEnemyCharacter>(nullptr, Centaur), EnemyTypesTestContent::LoadTypeClass(TEXT("Leech"))};
		for (const TCHAR* Name : EnemyTypesTestContent::GetTypeNames())
		{
			Classes.Add(EnemyTypesTestContent::LoadTypeClass(Name));
		}
		return Classes;
	}

	struct FAppearing
	{
		ShootingTest::FWorldFixture F{true};
		const UMaterializationSettings& Times = *GetDefault<UMaterializationSettings>();
		AEnemyCharacter* Enemy = nullptr;

		explicit FAppearing(UClass* Class)
		{
			EnemiesTest::SpawnFloor(F);
			const FTransform Place(FVector(0.0, 0.0, 200.0));
			Enemy = F.World->SpawnActorDeferred<AEnemyCharacter>(Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Enemy->GetMaterialization()->Appear();
			Enemy->FinishSpawning(Place);
		}
	};

	/** How many parts of the kind are seen. */
	int32 Count(const AEnemyCharacter& Enemy, const bool bCut)
	{
		return FindParts(Enemy).FilterByPredicate([bCut](const UMeshComponent* Part) { return IsCut(*Part) == bCut; }).Num();
	}

	/** Every material of every part that can be cut has Name at Value. */
	bool All(const AEnemyCharacter& Enemy, const TCHAR* Name, const float Value)
	{
		for (const UMeshComponent* Part : FindParts(Enemy))
		{
			for (const UMaterialInterface* Material : Part->GetMaterials())
			{
				if (Material && ReadScalar(*Material, TEXT("MaterializeCell")) > 0.f && !FMath::IsNearlyEqual(ReadScalar(*Material, Name), Value, 0.01f))
				{
					return false;
				}
			}
		}
		return true;
	}

	/** A solid material cannot show a cut. */
	bool IsSolid(const AEnemyCharacter& Enemy)
	{
		for (const UMeshComponent* Part : FindParts(Enemy))
		{
			for (const UMaterialInterface* Material : Part->GetMaterials())
			{
				if (Material && ReadScalar(*Material, TEXT("MaterializeCell")) > 0.f && Material->GetBlendMode() == BLEND_Opaque)
				{
					return true;
				}
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationEveryEnemyTest, "TypicalShooter.Materialization.EveryEnemyCanAppear", ShootingTest::Flags)
bool FMaterializationEveryEnemyTest::RunTest(const FString& Parameters)
{
	using namespace MaterializationEnemiesTest;
	for (UClass* Class : LoadClasses())
	{
		if (!TestNotNull(TEXT("The blueprint of an enemy"), Class))
		{
			continue;
		}
		const FString Name = Class->GetName();
		const FAppearing S(Class);
		const AEnemyCharacter& Enemy = *S.Enemy;
		S.F.Tick(0.5f * S.Times.DrawTime);
		TestNotNull(FString::Printf(TEXT("%s: the circle stands by it"), *Name), FindCircle(Enemy));
		TestTrue(FString::Printf(TEXT("%s: its body can be cut"), *Name), IsCut(*Enemy.GetMesh()));
		TestFalse(FString::Printf(TEXT("%s: a cut body is not solid"), *Name), IsSolid(Enemy));
		TestTrue(FString::Printf(TEXT("%s: nothing is there before the circle rises"), *Name), All(Enemy, TEXT("MaterializeCut"), 1.f) && All(Enemy, TEXT("MaterializeTop"), 0.f));
		TestTrue(FString::Printf(TEXT("%s: it is a hologram"), *Name), All(Enemy, TEXT("MaterializeHologram"), 1.f));
		TestEqual(FString::Printf(TEXT("%s: parts that cannot be cut wait"), *Name), Count(Enemy, false), 0);
		const int32 Cut = Count(Enemy, true);

		S.F.Tick(0.5f * S.Times.DrawTime + S.Times.RiseTime + 0.1f);
		TestTrue(FString::Printf(TEXT("%s: whole, in its own colours"), *Name), All(Enemy, TEXT("MaterializeCut"), 0.f) && All(Enemy, TEXT("MaterializeHologram"), 0.f));
		const AEnemyCharacter* Plain = S.F.World->SpawnActor<AEnemyCharacter>(Class, FTransform(FVector(1000.0, 0.0, 200.0)));
		TestEqual(FString::Printf(TEXT("%s: every part that can be cut is there"), *Name), Cut, Count(*Plain, true));
		TestEqual(FString::Printf(TEXT("%s: every other part came"), *Name), Count(Enemy, false), Count(*Plain, false));

		S.F.Tick(S.Times.FadeTime);
		TestTrue(FString::Printf(TEXT("%s: the circle is gone, no flash is left"), *Name), !FindCircle(Enemy) && All(Enemy, TEXT("MaterializeFlash"), 0.f));
		Enemy.GetMaterialization()->Vanish();
		S.F.Tick(S.Times.DrawTime + 0.5f * S.Times.RiseTime);
		TestTrue(FString::Printf(TEXT("%s: a hologram again while it vanishes"), *Name), All(Enemy, TEXT("MaterializeVanishes"), 1.f) && All(Enemy, TEXT("MaterializeHologram"), 1.f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMaterializationKilledAtOnceTest, "TypicalShooter.Materialization.KilledRightAfterItDiesAsUsual", ShootingTest::Flags)
bool FMaterializationKilledAtOnceTest::RunTest(const FString& Parameters)
{
	using namespace MaterializationEnemiesTest;
	for (UClass* Class : LoadClasses())
	{
		if (!Class)
		{
			continue;
		}
		const FString Name = Class->GetName();
		const FAppearing S(Class);
		S.F.Tick(S.Times.GetBodyTime() + 0.05f);
		EnemiesTest::Hit(S.Enemy, 1000000.f);
		// What its death hides stays hidden, though the circle is still going out.
		TArray<UMeshComponent*> Whole = FindParts(*S.Enemy).FilterByPredicate([](const UMeshComponent* Part) { return !IsCut(*Part); });
		for (UMeshComponent* Part : Whole)
		{
			Part->SetVisibility(false);
		}
		TestTrue(FString::Printf(TEXT("%s: it is dead"), *Name), S.Enemy->IsDead());
		S.F.Tick(0.5f * S.Times.FadeTime);
		for (const UMeshComponent* Part : Whole)
		{
			TestFalse(FString::Printf(TEXT("%s: %s stays hidden"), *Name, *Part->GetName()), Part->IsVisible());
		}
		TestTrue(FString::Printf(TEXT("%s: nothing cuts the dead body"), *Name), All(*S.Enemy, TEXT("MaterializeCut"), 0.f) && All(*S.Enemy, TEXT("MaterializeHologram"), 0.f));
	}
	return true;
}

#endif
