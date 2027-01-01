// Every enemy blueprint has its numbers for pushes and stuns (push and stun R3), the bosses resist pushes only (R11), and the
// validation catches what is missing.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AssetRegistry/IAssetRegistry.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/Blueprint.h"
#include "Misc/DataValidation.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"
#include "Tests/ShootingTestFixture.h"

namespace PushContentTest
{
	TArray<const AEnemyCharacter*> LoadEnemies()
	{
		FARFilter Filter;
		Filter.ClassPaths = {UBlueprint::StaticClass()->GetClassPathName()};
		Filter.PackagePaths = {TEXT("/Game/Enemies/Blueprints")};
		Filter.bRecursivePaths = true;
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssets(Filter, Assets);
		TArray<const AEnemyCharacter*> Enemies;
		for (const FAssetData& Asset : Assets)
		{
			const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());
			if (Blueprint && Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf<AEnemyCharacter>())
			{
				Enemies.Add(Blueprint->GeneratedClass->GetDefaultObject<AEnemyCharacter>());
			}
		}
		return Enemies;
	}

	bool IsValid(const FPushableSettings& Settings)
	{
		UPushableComponent* Component = NewObject<UPushableComponent>();
		Component->Settings = Settings;
		FDataValidationContext Context;
		return Component->IsDataValid(Context) != EDataValidationResult::Invalid;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushEnemiesHaveLimitsTest, "TypicalShooter.Push.EnemiesHaveLimits", ShootingTest::Flags)
bool FPushEnemiesHaveLimitsTest::RunTest(const FString& Parameters)
{
	using namespace PushContentTest;
	FPushableSettings Settings;
	TestFalse(TEXT("No numbers: an error"), IsValid(Settings));
	Settings.PushLimit = 100.f;
	Settings.StunThreshold = 100.f;
	TestFalse(TEXT("No stun duration: an error"), IsValid(Settings));
	Settings.StunDuration = 1.f;
	TestTrue(TEXT("All the numbers: valid"), IsValid(Settings));
	Settings.PushResistance = 1.5f;
	TestFalse(TEXT("A resistance over 1: an error"), IsValid(Settings));
	FPushableSettings Immovable;
	Immovable.PushResistance = 1.f;
	TestFalse(TEXT("Who cannot be pushed can still be stunned: without the numbers for it an error"), IsValid(Immovable));
	Immovable.StunThreshold = 100.f;
	Immovable.StunDuration = 1.f;
	TestTrue(TEXT("... but it needs no push limit"), IsValid(Immovable));
	Immovable.StunThreshold = 0.f;
	Immovable.StunResistance = 1.f;
	TestTrue(TEXT("Full resistance to both needs no other numbers"), IsValid(Immovable));

	const FPushRules& Rules = GetDefault<UPushSettings>()->Rules;
	TestTrue(TEXT("The project's rules are set"), Rules.PushDuration > 0.f && Rules.ExcessToStun > 0.f && Rules.StunFadeTime > 0.f
		&& Rules.StunGuardTime >= 0.f); // 0 = no guard

	const TArray<const AEnemyCharacter*> Enemies = LoadEnemies();
	TestTrue(TEXT("There are enemies"), Enemies.Num() > 0);
	int32 Bosses = 0;
	for (const AEnemyCharacter* Enemy : Enemies)
	{
		const FString Name = Enemy->GetClass()->GetName();
		const FPushableSettings& Type = Enemy->GetPushable()->Settings;
		TestTrue(Name + TEXT(" has valid numbers"), IsValid(Type));
		if (Name.StartsWith(TEXT("BP_Boss")))
		{
			++Bosses;
			TestTrue(Name + TEXT(": a boss is not pushed, but can be stunned"), Type.PushResistance == 1.f && Type.StunResistance < 1.f);
		}
		else
		{
			TestTrue(Name + TEXT(" can be pushed and stunned"), Type.PushResistance < 1.f && Type.StunResistance < 1.f);
		}
	}
	TestTrue(TEXT("There are bosses"), Bosses > 0);
	return true;
}

#endif
