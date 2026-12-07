// Editor commandlet that brings the content to the power sources feature (Docs/Features/PowerSources.md R16, R17), so
// it stays reproducible without hand edits:
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyPowerSourcesContent -unattended -nopause
// - BP_FirstPersonCharacter: StartingItems = DefaultLoadout::MakeStartingItems() (pain converter, weapons with
//   magazines); re-saving also drops the data of removed classes / properties.
// - Lvl_FirstPerson containers: the one with "Particle Core" gets an energy converter and batteries instead, another
//   one a soul converter and souls (PowerSourceItems); idempotent by item names.
// - Loot: DA_Loot_{Pain,Energy,Soul}Converter made from DA_Loot_ParticleCore (face shapes, rarities kept), the test
//   crate table picks them instead of the particle core.
// Run ImportHudAssets first when the item icons changed (they are looked up by name).

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyPowerSourcesContentCommandlet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UApplyPowerSourcesContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
