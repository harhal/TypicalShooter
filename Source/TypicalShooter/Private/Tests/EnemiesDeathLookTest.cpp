// Every enemy type dies its own way (Docs/Features/DeathEffects.md): a demon burns away, a robot spills its parts.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/DeathRagdollComponent.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDeathComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"

namespace EnemiesDeathLookTest
{
	/** Robots that wait for a new body and keep the old death until then. */
	const TArray<FString> Waiting = {TEXT("BP_Enemy_CyberDog_C"), TEXT("BP_Enemy_Leech_C")};

	TArray<UClass*> AllTypes()
	{
		TArray<FAssetData> Assets;
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetsByPath(TEXT("/Game/Enemies/Blueprints"), Assets, true);
		TArray<UClass*> Types;
		for (const FAssetData& Asset : Assets)
		{
			UClass* Class = LoadClass<AEnemyCharacter>(nullptr, *(Asset.GetObjectPathString() + TEXT("_C")), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Class)
			{
				Types.Add(Class);
			}
		}
		return Types;
	}

	/** Classes of the components that show how Enemy dies. */
	FString ListLooks(const AEnemyCharacter& Enemy)
	{
		TArray<FString> Looks;
		for (const UActorComponent* Component : Enemy.GetComponents())
		{
			const FString Class = Component->GetClass()->GetName();
			if (Class == TEXT("BP_DemonBurn_C") || Class == TEXT("BP_RobotSpillsParts_C"))
			{
				Looks.Add(Class);
			}
		}
		return FString::Join(Looks, TEXT(" "));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathLookTest, "TypicalShooter.Enemies.Death.EveryTypeHasItsLook", ShootingTest::Flags)
bool FEnemiesDeathLookTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathLookTest;
	const TArray<UClass*> Types = AllTypes();
	TestTrue(TEXT("There are enemy types"), Types.Num() > Waiting.Num());
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	for (UClass* Type : Types)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const AEnemyCharacter* Enemy = F.World->SpawnActor<AEnemyCharacter>(Type, FVector(0.0, 0.0, 300.0), FRotator::ZeroRotator, Params);
		const bool bDemon = Enemy->GetDeath()->Composition == EEnemyComposition::Demon;
		const TCHAR* Look = Waiting.Contains(Type->GetName()) ? TEXT("") : bDemon ? TEXT("BP_DemonBurn_C") : TEXT("BP_RobotSpillsParts_C");
		TestEqual(Type->GetName(), ListLooks(*Enemy), FString(Look));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathNoRagdollTest, "TypicalShooter.Enemies.Death.NobodyRagdolls", ShootingTest::Flags)
bool FEnemiesDeathNoRagdollTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesDeathLookTest;
	TestFalse(TEXT("A new type does not ragdoll unless it says so"), GetDefault<AEnemyCharacter>()->GetDeathRagdoll()->bRagdollOnDeath);
	for (UClass* Type : AllTypes())
	{
		if (Waiting.Contains(Type->GetName()))
		{
			continue;
		}
		const ShootingTest::FWorldFixture F(true);
		EnemiesTest::SpawnFloor(F);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const double Height = Type->GetDefaultObject<AEnemyCharacter>()->GetSimpleCollisionHalfHeight();
		AEnemyCharacter* Enemy = F.World->SpawnActor<AEnemyCharacter>(Type, FVector(0.0, 0.0, Height + 5.0), FRotator::ZeroRotator, Params);
		F.Tick(0.3f);
		Enemy->GetHealth()->Lose(Enemy->GetHealth()->GetMaxHealth());
		for (int32 Step = 0; Step < 5; ++Step)
		{
			F.Tick(0.2f);
			TestTrue(Type->GetName() + TEXT(": dead, no physics moves it"),
				Enemy->IsDead() && !Enemy->GetDeathRagdoll()->IsRagdolling() && !Enemy->GetMesh()->IsAnySimulatingPhysics());
		}
	}
	return true;
}

#endif
