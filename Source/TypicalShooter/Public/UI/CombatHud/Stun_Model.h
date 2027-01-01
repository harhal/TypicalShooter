// Combat HUD, the stun of an enemy (MVP; push and stun R19c-R20a, R22): what the server has told of it at the last hit; every
// machine finds what it is now by the server's clock. Implemented by UPushableComponent.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Stun_Model.generated.h"

struct FEnemyBarsLook;

/** All times are of the server's clock. */
USTRUCT()
struct TYPICALSHOOTER_API FHudStun
{
	GENERATED_BODY()

	/** Share of what stuns it, as it was at Time: the last peak. */
	UPROPERTY()
	float Peak = 0.f;

	/** Of the peak, lost per second since. */
	UPROPERTY()
	float Fade = 0.f;

	UPROPERTY()
	double Time = 0.0;

	UPROPERTY()
	double StunStart = -UE_BIG_NUMBER;

	UPROPERTY()
	double StunEnd = -UE_BIG_NUMBER;

	/** Nothing builds up till then. */
	UPROPERTY()
	double GuardEnd = -UE_BIG_NUMBER;

	/** The last push or stun it has felt. */
	UPROPERTY()
	double TouchTime = -UE_BIG_NUMBER;

	/** The last push it did not give way to at all. */
	UPROPERTY()
	double ResistTime = -UE_BIG_NUMBER;

	bool IsStunned(const double Now) const { return Now < StunEnd; }
	bool IsGuarded(const double Now) const { return !IsStunned(Now) && Now < GuardEnd; }

	float GetBuildup(double Now) const;
	/** Of the stun going on, from 1 down to 0. */
	float GetStunLeft(double Now) const;

	/** Stunned, and not in the dark half of the blinking before its end: the bar and the outline blink together by this. */
	bool IsLit(double Now, const FEnemyBarsLook& Look) const;
	/** It has just resisted a push. */
	bool IsGlinting(double Now, const FEnemyBarsLook& Look) const;
};

DECLARE_MULTICAST_DELEGATE(FHudStunChangedDelegate);

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UStun_Model : public UInterface
{
	GENERATED_BODY()
};

class IStun_Model
{
	GENERATED_BODY()
public:
	virtual const FHudStun& GetHudStun() const = 0;
	/** Fires on every hit it feels (server and clients), not while it fades. */
	virtual FHudStunChangedDelegate& GetHudStunChangedDelegate() = 0;
};
