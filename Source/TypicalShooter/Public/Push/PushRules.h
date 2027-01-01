// The numbers of pushing and stunning (Docs/Features/PushAndStun.md): what one type of enemy takes, and the rules common
// to the whole game.

#pragma once

#include "CoreMinimal.h"
#include "PushRules.generated.h"

/** What one type takes; set in its blueprint. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPushableSettings
{
	GENERATED_BODY()

	/** Share of every push that disappears: 0 takes it all, 1 is never pushed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0", ClampMax = "1"))
	float PushResistance = 0.f;

	/** The most it is pushed at once, all pushes together; the excess turns into stun. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0", Units = "cm/s"))
	float PushLimit = 0.f;

	/** Share of every stun that disappears: 0 takes it all, 1 is never stunned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stun", meta = (ClampMin = "0", ClampMax = "1"))
	float StunResistance = 0.f;

	/** The stun built up that stuns it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stun", meta = (ClampMin = "0"))
	float StunThreshold = 0.f;

	/** How long it stays stunned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stun", meta = (ClampMin = "0", Units = "s"))
	float StunDuration = 0.f;
};

/** The same for everyone. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FPushRules
{
	GENERATED_BODY()

	/** A push fades evenly to nothing within this time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0", Units = "s"))
	float PushDuration = 0.f;

	/** Stun made of every 1 cm/s of push that was not accepted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Push", meta = (ClampMin = "0"))
	float ExcessToStun = 0.f;

	/** A full buildup fades evenly to nothing within this time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stun", meta = (ClampMin = "0", Units = "s"))
	float StunFadeTime = 0.f;

	/** After a stun ends, nothing builds up for this long; 0 = no guard. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stun", meta = (ClampMin = "0", Units = "s"))
	float StunGuardTime = 0.f;
};
