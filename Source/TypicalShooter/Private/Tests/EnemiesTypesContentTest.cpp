// The enemy types' content (enemy tactics R21, edited by hand): a blueprint per type with BP_Enemy's AI
// controller (the behaviour StateTree), the summoner calling the cyber dog blueprint, and every type in some arena style's
// pool next to the Enforcer; BP_Enemy (the mannequin) is not its parent and fights in no pool.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRitualAbility.h"
#include "Enemies/EnemyCharacter.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyCaster.h"
#include "Enemies/Types/EnemyCyberDog.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemySummoner.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "Tests/ShootingTestFixture.h"

namespace EnemiesTypesContentTest
{
	UClass* ParentOf(const FString& Name)
	{
		using namespace EnemyTypesTestContent;
		const TMap<FString, UClass*> Parents = {
			{CyberDog, AEnemyCyberDog::StaticClass()}, {ImpDrone, AEnemyImpDrone::StaticClass()},
			{Caster, AEnemyCaster::StaticClass()},
			{Buffer, AEnemyBuffer::StaticClass()}, {Summoner, AEnemySummoner::StaticClass()}};
		return Parents.FindRef(Name);
	}

	const ULevelArenaStyle* LoadStyle(const TCHAR* Name)
	{
		const FString Kind = FString(Name).RightChop(FCString::Strlen(TEXT("DA_ArenaStyle_")));
		return LoadObject<ULevelArenaStyle>(nullptr,
			*FString::Printf(TEXT("/Game/Levels/Styles/Common/Common/Arena_%s/%s.%s"), *Kind, Name, Name));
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
	const UClass* Shooter = LoadClass<AEnemyCharacter>(nullptr, EnemyTypesTestContent::ShooterPath);
	if (!TestNotNull(TEXT("BP_Enemy"), Shooter))
	{
		return false;
	}
	const UClass* Enforcer = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
	if (!TestNotNull(TEXT("BP_Enemy_Enforcer"), Enforcer))
	{
		return false;
	}
	const TSubclassOf<AController> Controller = Shooter->GetDefaultObject<APawn>()->AIControllerClass;
	TestFalse(TEXT("BP_Enemy_Enforcer is a child of the mannequin BP_Enemy"), Enforcer->IsChildOf(Shooter));
	TestTrue(TEXT("BP_Enemy_Enforcer has BP_Enemy's AI controller"),
		Enforcer->GetDefaultObject<APawn>()->AIControllerClass.Get() == Controller.Get());
	const ULevelArenaStyle* Styles[] = {LoadStyle(TEXT("DA_ArenaStyle_Security")), LoadStyle(TEXT("DA_ArenaStyle_Ritual")),
		LoadStyle(TEXT("DA_ArenaStyle_Hellfire"))};
	for (const ULevelArenaStyle* Style : Styles)
	{
		TestTrue(TEXT("An arena style fields BP_Enemy_Enforcer"), InPool(Style, Enforcer));
		TestFalse(TEXT("An arena style fields the mannequin BP_Enemy"), InPool(Style, Shooter));
	}
	for (const TCHAR* Name : EnemyTypesTestContent::GetTypeNames())
	{
		const UClass* Class = EnemyTypesTestContent::LoadTypeClass(Name);
		if (!TestNotNull(FString::Printf(TEXT("BP_Enemy_%s"), Name), Class))
		{
			continue;
		}
		TestTrue(FString::Printf(TEXT("BP_Enemy_%s is a %s"), Name, *ParentOf(Name)->GetName()), Class->IsChildOf(ParentOf(Name)));
		TestTrue(FString::Printf(TEXT("BP_Enemy_%s has BP_Enemy's AI controller"), Name),
			Class->GetDefaultObject<APawn>()->AIControllerClass.Get() == Controller.Get());
		// The scavenger took the dog's place in the waves (ServiceRobots, 2027-01-02): the dog only comes with the summoner.
		TestEqual(FString::Printf(TEXT("BP_Enemy_%s fights in some arena style"), Name),
			InPool(Styles[0], Class) || InPool(Styles[1], Class) || InPool(Styles[2], Class), FString(Name) != EnemyTypesTestContent::CyberDog);
	}
	const UClass* Scavenger = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Scavenger);
	for (const ULevelArenaStyle* Style : Styles)
	{
		TestTrue(TEXT("The scavenger comes to every arena"), InPool(Style, Scavenger));
	}
	const UClass* Summoner = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Summoner);
	const UClass* Dog = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::CyberDog);
	if (Summoner && Dog)
	{
		const TArray<TSubclassOf<UEnemyAbility>>& Abilities = Summoner->GetDefaultObject<AEnemyCharacter>()->GetAbilities()->Abilities;
		const UEnemyRitualAbility* Ritual = Abilities.IsEmpty() ? nullptr : Cast<UEnemyRitualAbility>(Abilities[0].GetDefaultObject());
		TestTrue(TEXT("The summoner calls BP_Enemy_CyberDog"), Ritual && Ritual->MinionClass.Get() == Dog);
	}
	return true;
}

#endif
