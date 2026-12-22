// Charges of a setup's power sources during a fight (BalanceLab R0b1): every use of a receiver is paid by the sources feeding
// it, an emptied source is off while it refills from its resource (power sources R2-R11).

#pragma once

#include "CoreMinimal.h"
#include "PowerGrid/PowerGridFragment.h"

/** Where a setup's receivers get their charges from. Without an entry a receiver charges for free. */
struct FBalanceSupply
{
	struct FReceiver
	{
		/** Indices of the sources feeding it. */
		TArray<int32> Sources;
		int32 RequiredPower = 0;
	};

	TArray<FPowerSourceParams> Sources;
	/** By EReceiverSlot. */
	TMap<EReceiverSlot, FReceiver> Receivers;
	/** Charged ones in the setup. */
	int32 NumBatteries = 0;
	int32 NumSouls = 0;
};

/** The supply during one fight, every source full at the start. */
class TYPICALSHOOTEREDITOR_API FBalancePower
{
public:
	/** Supply must outlive this object. */
	FBalancePower(const FBalanceSupply& Supply, float MaxHealth);

	/** Pays for one use of the receiver in Slot; false = it is not powered now. */
	bool TryCharge(EReceiverSlot Slot);

	/** Ends the refills due by Time and starts the ones that can be paid. A pain converter adds its price to DamageTaken; it
	 *  never kills, but goes on once the player is dead: the lab counts the damage beyond the player's health. */
	void Update(float Time, float& DamageTaken);

	/** UE_BIG_NUMBER if nothing refills. */
	float GetNextRefillTime() const;

	/** Health taken by pain converters. */
	float GetHealthPaid() const { return HealthPaid; }

private:
	struct FSourceState
	{
		int32 Charge = 0;
		float RefillEnd = UE_BIG_NUMBER;
	};

	bool IsWorking(int32 Source) const;
	bool TryTakeResource(const FPowerSourceParams& Source, float& DamageTaken);

	const FBalanceSupply& Supply;
	float MaxHealth;
	int32 NumBatteries;
	int32 NumSouls;
	float HealthPaid = 0.f;
	/** Parallel to the supply's sources. */
	TArray<FSourceState> States;
};
