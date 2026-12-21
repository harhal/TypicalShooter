// The enemy types' content (enemy tactics R21), made by -run=ApplyEnemyContent: a blueprint per type with BP_Enemy's AI
// controller (the behaviour StateTree), the summoner calling the cyber dog blueprint, and every type in some arena style's
// pool next to BP_Enemy.

#include "Content/ContentLayout.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyTypesContent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyHacker.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemySummoner.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Tests/ShootingTestFixture.h"

namespace EnemiesTypesContentTest
{
	UClass* ParentOf(const FString& Name)
	{
		using namespace EnemyTypesContent;
		const TMap<FString, UClass*> Parents = {
			{CyberDog, AEnemyCyberDog::StaticClass()}, {ImpDrone, AEnemyImpDrone::StaticClass()},
			{Caster, AEnemyCaster::StaticClass()}, {Hacker, AEnemyHacker::StaticClass()},
			{Buffer, AEnemyBuffer::StaticClass()}, {Summoner, AEnemySummoner::StaticClass()}};
		return Parents.FindRef(Name);
	}

	const ULevelArenaStyle* LoadStyle(const TCHAR* Name)
	{
		return LoadObject<ULevelArenaStyle>(nullptr, *ContentLayout::ToObjectPath(ContentLayout::GetGreyPath(Name)));
	}

	bool InPool(const ULevelArenaStyle* Style, const UClass* Class)
	{
		return Style && Style->Encounter
			&& Style->Encounter->Enemies.ContainsByPredicate([Class](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass == Class; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesContentTest, "TypicalShooter.Enemies.Types.Content",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FEnemiesTypesContentTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesContentTest;
	const UClass* Shooter = LoadClass<AEnemyCharacter>(nullptr, EnemyTypesContent::ShooterPath);
	if (!TestNotNull(TEXT("BP_Enemy"), Shooter))
	{
		return false;
	}
	const TSubclassOf<AController> Controller = Shooter->GetDefaultObject<APawn>()->AIControllerClass;
	const ULevelArenaStyle* Styles[] = {LoadStyle(TEXT("DA_ArenaStyle_Security")), LoadStyle(TEXT("DA_ArenaStyle_Ritual")),
		LoadStyle(TEXT("DA_ArenaStyle_Hellfire"))};
	for (const ULevelArenaStyle* Style : Styles)
	{
		TestTrue(TEXT("An arena style keeps BP_Enemy"), InPool(Style, Shooter));
	}
	for (const TCHAR* Name : EnemyTypesContent::GetTypeNames())
	{
		const UClass* Class = EnemyTypesContent::LoadTypeClass(Name);
		if (!TestNotNull(FString::Printf(TEXT("BP_Enemy_%s"), Name), Class))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("BP_Enemy_%s is a %s"), Name, *ParentOf(Name)->GetName()), Class->IsChildOf(ParentOf(Name)));
		TestTrue(FString::Printf(TEXT("BP_Enemy_%s has BP_Enemy's AI controller"), Name),
			Class->GetDefaultObject<APawn>()->AIControllerClass.Get() == Controller.Get());
		TestTrue(FString::Printf(TEXT("BP_Enemy_%s fights in some arena style"), Name),
			InPool(Styles[0], Class) || InPool(Styles[1], Class) || InPool(Styles[2], Class));
	}
	const UClass* Summoner = EnemyTypesContent::LoadTypeClass(EnemyTypesContent::Summoner);
	const UClass* Dog = EnemyTypesContent::LoadTypeClass(EnemyTypesContent::CyberDog);
	if (Summoner && Dog)
	{
		TestTrue(TEXT("The summoner calls BP_Enemy_CyberDog"), Summoner->GetDefaultObject<AEnemySummoner>()->MinionClass.Get() == Dog);
	}
	return true;
}

#endif
