// The curse of a weapon's shots and explosions (ItemUpgrades R4; receiver abilities R21, R22): given by an upgrade or by a rule of the
// weapon itself.

#pragma once

#include "CoreMinimal.h"
#include "Curses/ReceiverCurse.h"
#include "ItemBuild/ItemBehavior.h"
#include "StructUtils/InstancedStruct.h"
#include "ItemCurse.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "Curse"))
struct TYPICALSHOOTER_API FItemCurse : public FItemBehavior
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Curse", meta = (ExcludeBaseStruct))
	TInstancedStruct<FReceiverCurse> Curse;
};
