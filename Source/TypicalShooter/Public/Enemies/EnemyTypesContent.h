// Content of the enemy types (enemy tactics R21): where their blueprints live, which arena styles field them and the
// extra waves of Lvl_FirstPerson. The blueprints and the level waves are made by -run=ApplyEnemyContent; the arena pools
// are filled by it and by -run=ApplyLevelGenContent (RunContent), so neither drops the types.

#pragma once

#include "CoreMinimal.h"

class AEnemyCharacter;
class ULevelEncounter;
struct FEnemyWave;

namespace EnemyTypesContent
{
	/** Blueprint folder of the enemies (BP_Enemy = the shooter). */
	inline constexpr const TCHAR* Folder = TEXT("/Game/Enemies/Blueprints/Common/Common/Common");

	inline constexpr const TCHAR* ShooterPath = TEXT("/Game/Enemies/Blueprints/Common/Common/Common/BP_Enemy.BP_Enemy_C");

	/** Type names: BP_Enemy_<Name>. */
	inline constexpr const TCHAR* CyberDog = TEXT("CyberDog");
	inline constexpr const TCHAR* ImpDrone = TEXT("ImpDrone");
	inline constexpr const TCHAR* Caster = TEXT("Caster");
	inline constexpr const TCHAR* Hacker = TEXT("Hacker");
	inline constexpr const TCHAR* Buffer = TEXT("Buffer");
	inline constexpr const TCHAR* Summoner = TEXT("Summoner");

	TYPICALSHOOTER_API TArray<const TCHAR*> GetTypeNames();

	/** "/Game/Enemies/Blueprints/BP_Enemy_<Name>.BP_Enemy_<Name>_C". */
	TYPICALSHOOTER_API FString GetClassPath(const TCHAR* Name);

	/** The type's blueprint class (loaded), nullptr if it was not made yet. */
	TYPICALSHOOTER_API UClass* LoadTypeClass(const TCHAR* Name);

	/** Arena styles made by RunContent. */
	enum class EArenaStyle : uint8 { Security, Ritual, Hellfire };

	/** Adds the types that suit Kind to Encounter's pool (missing blueprints are skipped); entries of these classes are
	 *  replaced, other entries kept. */
	TYPICALSHOOTER_API void AddTypesToPool(ULevelEncounter& Encounter, EArenaStyle Kind);

	/** Waves of the types after Lvl_FirstPerson's three shooter waves (missing blueprints are skipped). */
	TYPICALSHOOTER_API TArray<FEnemyWave> MakeTypeWaves();
}
