// Who takes cover (enemy tactics R9): per enemy class and role - never, under threat (fire, retreat; R4) or always.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Coordination/EnemyRole.h"
#include "EnemyCoverUse.generated.h"

UENUM(BlueprintType)
enum class EEnemyCoverUse : uint8
{
	Never,
	/** Under fire without a token, or retreating. */
	UnderThreat,
	Always,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FEnemyCoverUseByRole
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover")
	EEnemyCoverUse Pressure = EEnemyCoverUse::UnderThreat;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover")
	EEnemyCoverUse Flank = EEnemyCoverUse::Never;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover")
	EEnemyCoverUse Cover = EEnemyCoverUse::Always;

	/** Hides only behind covers it can stand behind. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cover")
	bool bHighOnly = false;

	EEnemyCoverUse Get(EEnemyRole Role) const;
};

namespace EnemyCoverUse
{
	TYPICALSHOOTER_API bool WantsCover(EEnemyCoverUse Use, bool bThreatened);
}
