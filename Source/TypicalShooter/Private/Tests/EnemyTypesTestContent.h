// Where the enemy type blueprints live (enemy tactics R21): BP_Enemy (the shooter) and BP_Enemy_<Type>, edited by hand.
// Shared by the enemy type content and flow tests.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Enemies/EnemyCharacter.h"

namespace EnemyTypesTestContent
{
	inline const TCHAR* ShooterPath = TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C");

	/** The stand-in for a boss, a large grey shooter. */
	inline const TCHAR* GreyBossPath = TEXT("/Game/Enemies/Blueprints/Common/Test/Common/BP_Boss.BP_Boss_C");

	/** The shooter that fights in the arenas, the robot; not one of GetTypeNames(). */
	inline const TCHAR* Enforcer = TEXT("Enforcer");

	/** The service robot that takes the cyber dog's place (ScavengerBody.md); in no arena yet, so not one of GetTypeNames(). */
	inline const TCHAR* Scavenger = TEXT("Scavenger");

	inline const TCHAR* CyberDog = TEXT("CyberDog");
	inline const TCHAR* ImpDrone = TEXT("ImpDrone");
	inline const TCHAR* Caster = TEXT("Caster");
	inline const TCHAR* Buffer = TEXT("Buffer");
	inline const TCHAR* Summoner = TEXT("Summoner");

	inline TArray<const TCHAR*> GetTypeNames()
	{
		return {CyberDog, ImpDrone, Caster, Buffer, Summoner};
	}

	/** BP_Enemy_<Name>'s class, nullptr if the blueprint is missing. */
	inline UClass* LoadTypeClass(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy_%s.BP_Enemy_%s_C"), Name, Name);
		return LoadClass<AEnemyCharacter>(nullptr, *Path);
	}
}

#endif
