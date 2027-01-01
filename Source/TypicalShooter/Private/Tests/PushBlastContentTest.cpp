// Every blast of the game pushes (push and stun R16): rules of the hand-edited blueprints, no exact numbers.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Enemies/EnemyTankComponent.h"
#include "Enemies/Types/EnemyRocket.h"
#include "NeoPlasma/NeoPlasmaContainer.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "Tests/PushEnemyTypes.h"
#include "Tests/ShootingTestFixture.h"

namespace PushBlastContentTest
{
	/** The defaults of every blueprint made from T. */
	template <typename T>
	TArray<const T*> LoadDefaults()
	{
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssetsByClass(UBlueprint::StaticClass()->GetClassPathName(), Assets);
		TArray<const T*> Found;
		for (const FAssetData& Asset : Assets)
		{
			FString Parent;
			if (!Asset.GetTagValue(FBlueprintTags::NativeParentClassPath, Parent) || !Parent.Contains(T::StaticClass()->GetName()))
			{
				continue;
			}
			const UBlueprint* Blueprint = Cast<UBlueprint>(Asset.GetAsset());
			if (Blueprint && Blueprint->GeneratedClass && Blueprint->GeneratedClass->IsChildOf<T>())
			{
				Found.Add(Blueprint->GeneratedClass->GetDefaultObject<T>());
			}
		}
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPushBlastContentTest, "TypicalShooter.Push.Content.EveryBlastPushes", ShootingTest::Flags)
bool FPushBlastContentTest::RunTest(const FString& Parameters)
{
	using namespace PushBlastContentTest;
	const auto Check = [this](const auto& All, const TCHAR* What, const auto& GetPush)
	{
		TestTrue(FString(What) + TEXT(": there are some"), All.Num() > 0);
		for (const auto* Each : All)
		{
			TestTrue(Each->GetClass()->GetName() + TEXT(" pushes"), GetPush(*Each).Push > 0.f);
		}
	};
	Check(LoadDefaults<ANeoPlasmaCore>(), TEXT("Cores"), [](const ANeoPlasmaCore& Core) { return Core.Blast.Push; });
	Check(LoadDefaults<ANeoPlasmaContainer>(), TEXT("Containers"), [](const ANeoPlasmaContainer& Container) { return Container.Battery.Blast.Push; });
	Check(LoadDefaults<AEnemyRocket>(), TEXT("Rockets"), [](const AEnemyRocket& Rocket) { return Rocket.BlastPush; });
	int32 Tanks = 0;
	for (const AEnemyCharacter* Enemy : PushTest::LoadEnemies())
	{
		AActor::ForEachComponentOfActorClassDefault<UEnemyTankComponent>(Enemy->GetClass(), [&](const UEnemyTankComponent* Tank)
		{
			++Tanks;
			TestTrue(Enemy->GetClass()->GetName() + TEXT(": its tank pushes"), Tank->Battery.Blast.Push.Push > 0.f);
			return true;
		});
	}
	TestTrue(TEXT("Some enemy carries a tank"), Tanks > 0);
	return true;
}

#endif
