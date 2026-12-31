// The weapon in hand smokes while it is jammed (ItemUpgrades R19), on every machine. Ticks only while there is smoke.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Weapons/SmokePuffs.h"
#include "WeaponSmokeComponent.generated.h"

class UActiveWeaponComponent;
class UInstancedStaticMeshComponent;
class USlotHeatComponent;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UWeaponSmokeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponSmokeComponent();

	/** The weapon in hand is jammed. */
	bool IsSmoking() const;
	/** In the air, also the ones of a weapon that no longer smokes. */
	int32 GetPuffCount() const { return Puffs.Num(); }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void HandleChanged();
	/** The muzzle as this machine draws it: of the first person weapon for the player itself, of the body's one for the others. */
	FVector FindMuzzle() const;
	void Draw();

	TWeakObjectPtr<USlotHeatComponent> Heat;
	TWeakObjectPtr<UActiveWeaponComponent> Weapons;
	FSmokePuffs Puffs;

	/** One instance a puff. */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Meshes;
};
