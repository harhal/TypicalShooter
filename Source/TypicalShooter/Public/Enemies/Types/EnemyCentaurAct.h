// What part of its attack the centaur boss is at (Docs/Features/BossCentaur.md, R34): on every machine its animation shows it.

#pragma once

#include "CoreMinimal.h"
#include "EnemyCentaurAct.generated.h"

UENUM(BlueprintType)
enum class EEnemyCentaurAct : uint8
{
	/** No attack: it stands or walks. */
	None,
	/** The bucket goes over the head. */
	Swing,
	/** The bucket comes down and lies there. */
	Strike,
	/** Crouched, the launcher turns up. */
	Brace,
	/** The rockets leave. */
	Salvo,
	/** Pawing the ground before the gallop. */
	Paw,
	Gallop,
	/** The gallop is over, not broken. */
	Brake,
};

/** Replicated as one: the duration belongs to its act. */
USTRUCT()
struct FEnemyCentaurActState
{
	GENERATED_BODY()

	UPROPERTY()
	EEnemyCentaurAct Act = EEnemyCentaurAct::None;

	/** How long the ability gives it, s; 0: until the next one. */
	UPROPERTY()
	float Duration = 0.f;
};
