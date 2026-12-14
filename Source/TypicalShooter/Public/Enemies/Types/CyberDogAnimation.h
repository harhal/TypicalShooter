// Which clip the cyber dog's body plays (Docs/Features/EnemyTactics.md, "Кибер-пёс: меш"): idle / walk / run by ground
// speed, and the attack's own clips by its melee state - the crouch of the wind-up and the bite of the recovery fitted to
// those states' durations, the leap looping during the lunge, the death clip once. Pure: the dog feeds it on every
// machine (its melee state and death are replicated) and plays the result through UClipBlendAnimInstance.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/EnemyMeleeState.h"
#include "CyberDogAnimation.generated.h"

class UAnimSequenceBase;

UENUM()
enum class ECyberDogClip : uint8
{
	Idle,
	Walk,
	Run,
	WindUp,
	Lunge,
	Recover,
	Death,
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FCyberDogClips
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Idle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Walk;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Run;

	/** The crouch before the lunge, fitted to WindUpTime. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> WindUp;

	/** Looped during the lunge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Lunge;

	/** The bite at the lunge's end, fitted to RecoverTime. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Recover;

	/** Played once on death (instead of a ragdoll). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clips")
	TObjectPtr<UAnimSequenceBase> Death;

	UAnimSequenceBase* Get(ECyberDogClip Clip) const;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FCyberDogAnimTuning
{
	GENERATED_BODY()

	/** Below this ground speed it stands (idle), cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (Units = "CentimetersPerSecond"))
	float IdleSpeed = 20.f;

	/** From this ground speed on it runs, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (Units = "CentimetersPerSecond"))
	float RunSpeed = 300.f;

	/** Ground speed the walk clip was made for (rate 1), cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (Units = "CentimetersPerSecond"))
	float WalkClipSpeed = 150.f;

	/** Ground speed the run clip was made for (rate 1), cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (Units = "CentimetersPerSecond"))
	float RunClipSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.1"))
	float MinRate = 0.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0.1"))
	float MaxRate = 1.8f;

	/** Crossfade between clips, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation", meta = (ClampMin = "0"))
	float BlendTime = 0.15f;
};

namespace CyberDogAnimation
{
	struct FPick
	{
		ECyberDogClip Clip = ECyberDogClip::Idle;
		bool bLoop = true;
		float Rate = 1.f;
		/** Play the clip once over the melee state's duration (Rate is then up to the caller). */
		bool bFitToState = false;
	};

	/** bDead wins over everything: the death clip, once. */
	TYPICALSHOOTER_API FPick Pick(EEnemyMeleeState State, float GroundSpeed, const FCyberDogAnimTuning& Tuning, bool bDead = false);
}
