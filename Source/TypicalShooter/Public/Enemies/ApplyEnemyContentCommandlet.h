// Editor commandlet that brings the enemy types into the content (enemy tactics R21), reproducibly:
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyEnemyContent -unattended -nopause
// - /Game/Enemies/Blueprints/BP_Enemy_<Type>: a blueprint per enemy type class, with BP_Enemy's AI controller (the
//   behaviour StateTree); the summoner calls BP_Enemy_CyberDog.
// - The encounters DA_Encounter_Security / _Ritual / _Hellfire (of the arena styles) field the types
//   (EnemyTypesContent::AddTypesToPool).
// - Lvl_FirstPerson's wave spawners: their first three (shooter) waves, then waves of the types.
// Idempotent; run it again after -run=ApplyLevelGenContent only if the encounters were made before the blueprints.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyEnemyContentCommandlet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UApplyEnemyContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
