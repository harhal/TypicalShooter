// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "PowerGrid/StartingInventoryItem.h"
#include "Shooting/AttackTypes.h"
#include "Shooting/ShotMuzzle.h"
#include "TypicalShooterCharacter.generated.h"

class UCharacterActionAnimComponent;
class UCameraStateEffectsComponent;
class UAttackAttributeSet;
class UCharacterStatsAttributeSet;
class UAttackInputComponent;
class UWeaponKickComponent;
class UReceiverCooldownsComponent;
class UPowerSourceRefillComponent;
class UReceiverChargeComponent;
class UPowerSourcesStatusComponent;
class UShieldComponent;
class UItemJumpComponent;
class USlotAbilityComponent;
class UGameplayAbility;
class UGameplayEffect;
class UGasDamageReceiverComponent;
class UHealthAttributeSet;
class UHealthComponent;
class UPlayerLifeComponent;
class URebirthComponent;
class UMovementAttributeSet;
class UMovementAttributesComponent;
class UInteractionComponent;
class UInventoryComponent;
class UItemBuildComponent;
class UActiveWeaponComponent;
class UInventoryAreasComponent;
class USlotLevelsComponent;
class UWeaponAbilityComponent;
class USlotHeatComponent;
class UWeaponSwitchInputComponent;
class UPowerGridComponent;
class UPowerEffectsComponent;
class UReceiverAbilitiesComponent;
class UReceiverSlotsStatusComponent;
class USlotHeatStatusComponent;
class UCharacterStatsStatusComponent;
class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class ATypicalShooterCharacter : public ACharacter, public IAbilitySystemInterface, public IShotMuzzle
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** Bone or socket of the first person mesh that holds the camera. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	FName CameraSocket;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MouseLookAction;

	UPROPERTY(EditAnywhere, Category ="GAS")
	UAbilitySystemComponent* Gas;

	UPROPERTY(EditAnywhere, Category ="User Interaction")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	/** The player's own items. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Inventory", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInventoryComponent> InventoryComponent;

	/** Areas of the inventory the player has opened for good (ItemUpgrades R27). */
	UPROPERTY(VisibleAnywhere, Category ="Inventory")
	TObjectPtr<UInventoryAreasComponent> InventoryAreas;

	/** Upgrades of the slots' base power the player has made for good (ItemUpgrades R46). */
	UPROPERTY(VisibleAnywhere, Category ="Inventory")
	TObjectPtr<USlotLevelsComponent> SlotLevels;

	/** What works in the inventory's slots (ItemUpgrades R3). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Inventory", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UItemBuildComponent> ItemBuilds;

	/** Heat of the weapon slots (ItemUpgrades R17). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Attack", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USlotHeatComponent> SlotHeat;

	/** Which weapon is in hand (ItemUpgrades R16). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Attack", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UActiveWeaponComponent> ActiveWeapon;

	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UWeaponAbilityComponent> WeaponAbility;

	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UWeaponSwitchInputComponent> WeaponSwitchInput;

	/** Power grid of InventoryComponent's items. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Inventory", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPowerGridComponent> PowerGrid;

	/** Projectiles start here (tagged "Muzzle") when the first person arms hold no weapon; follows the camera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Attack", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> Muzzle;

	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UAttackInputComponent> AttackInput;

	/** Aim kick of weapon recoil on the owning client (receiver abilities R12). */
	UPROPERTY(VisibleAnywhere, Category = "Shooting")
	TObjectPtr<UWeaponKickComponent> WeaponKick;

	UPROPERTY()
	TObjectPtr<UAttackAttributeSet> AttackAttributes;

	/** Character stats: bonuses of items (receiver abilities R6). */
	UPROPERTY()
	TObjectPtr<UCharacterStatsAttributeSet> StatsAttributes;

	/** Player health (enemies' shots). */
	UPROPERTY()
	TObjectPtr<UHealthAttributeSet> HealthAttributes;

	/** Refills at zero for now: the player is immortal. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Health", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UHealthComponent> Health;

	/** Death in a run (GameLoop R12); immortal unless the run makes it mortal. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPlayerLifeComponent> Life;

	/** Survives a lethal hit once a level with an item in the rebirth slot (item upgrades R25). */
	UPROPERTY(VisibleAnywhere, Category = "Health")
	TObjectPtr<URebirthComponent> Rebirth;

	/** Hit markers of this pawn's shots, shown by the crosshair (enemy tactics R26). */
	UPROPERTY(VisibleAnywhere, Category ="Shooting", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UHitMarkerComponent> HitMarkers;

	UPROPERTY(VisibleAnywhere, Category ="Health")
	TObjectPtr<UGasDamageReceiverComponent> DamageReceiver;

	/** Jump power / air control (power grid R6c), mirrored into the movement component by MovementAttributes. */
	UPROPERTY()
	TObjectPtr<UMovementAttributeSet> MovementAttributeSet;

	UPROPERTY(VisibleAnywhere, Category ="Movement")
	TObjectPtr<UMovementAttributesComponent> MovementAttributes;

	/** One-shot animations (fire, interact) from the character's anim set (locomotion). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Animation", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCharacterActionAnimComponent> ActionAnims;

	/** First person camera reactions to movement states (sprint field of view; locomotion R7). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraStateEffectsComponent> CameraEffects;

	/** The jump without an item in the jump slot, given at BeginPlay and bound to the jump button (EAttackInputID::Jump). */
	UPROPERTY(EditDefaultsOnly, Category ="Movement")
	TSubclassOf<UGameplayAbility> JumpAbility;

	/** The dodge, there once the dodge area is open, unless the item in its slot has its own (EAttackInputID::Dodge). */
	UPROPERTY(EditDefaultsOnly, Category ="Movement")
	TSubclassOf<UGameplayAbility> DodgeAbility;

	/** Sprint (locomotion R2), granted on the server at BeginPlay, bound to EAttackInputID::Sprint (Shift / L3). */
	UPROPERTY(EditDefaultsOnly, Category ="Movement")
	TSubclassOf<UGameplayAbility> SprintAbility;

	/** Active cooling of the weapon in hand (item upgrades R20), granted on the server with the inventory's slots, bound to
	 *  EAttackInputID::Cooling (R / B). */
	UPROPERTY(EditDefaultsOnly, Category ="Weapons")
	TSubclassOf<UGameplayAbility> WeaponCoolingAbility;

	/** The same for the shield in its slot, bound to EAttackInputID::Shield (Q / LB). */
	UPROPERTY(EditDefaultsOnly, Category ="Shield")
	TSubclassOf<UGameplayAbility> ShieldCoolingAbility;

	/** Grants the abilities of the grenade and shield receivers working in the power grid's slots. */
	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UReceiverAbilitiesComponent> ReceiverAbilities;

	/** Applies the threshold effects of the inventory items (power grid R13-R14a). */
	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UPowerEffectsComponent> PowerEffects;

	/** Refills the emptied power sources in the inventory (power sources R3, R4). */
	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UPowerSourceRefillComponent> PowerSourceRefill;

	/** Charges the receivers working in their slots from the sources feeding them (power sources R7, R8). */
	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UReceiverChargeComponent> ReceiverCharge;

	/** HUD model of the power sources (power sources R13). */
	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UPowerSourcesStatusComponent> PowerSourcesStatus;

	/** HUD model of the grenade / shield slots (combat HUD MVP). */
	UPROPERTY(VisibleAnywhere, Category ="Attack")
	TObjectPtr<UReceiverSlotsStatusComponent> ReceiverSlotsStatus;

	/** Heat of the weapons and the shield for the HUD. */
	UPROPERTY(VisibleAnywhere, Category = "Components")
	TObjectPtr<USlotHeatStatusComponent> SlotHeatStatus;

	/** Inventory screen model of the health and character stats (InventoryUI R-S5). */
	UPROPERTY(VisibleAnywhere, Category ="Stats")
	TObjectPtr<UCharacterStatsStatusComponent> StatsStatus;

	/** Cooldowns of the grenade / shield slots (receiver abilities R16). */
	UPROPERTY(VisibleAnywhere, Category = "Power Grid")
	TObjectPtr<UReceiverCooldownsComponent> ReceiverCooldowns;

	/** Raised by the shield ability, stops damage before armor (receiver abilities R17, R18). */
	UPROPERTY(VisibleAnywhere, Category = "Shield")
	TObjectPtr<UShieldComponent> Shield;

	/** Gives JumpAbility and DodgeAbility, or those of the items in their slots. */
	UPROPERTY(VisibleAnywhere, Category = "Movement")
	TObjectPtr<USlotAbilityComponent> SlotAbilities;

	/** The numbers of the jump of the item in the jump slot. */
	UPROPERTY(VisibleAnywhere, Category = "Movement")
	TObjectPtr<UItemJumpComponent> ItemJump;

	/** Placed into the inventory on the server at BeginPlay. */
	UPROPERTY(EditDefaultsOnly, Category ="Inventory")
	TArray<FStartingInventoryItem> StartingItems;

public:
	/** Uses UTSCharacterMovementComponent (locomotion); the default argument keeps subclasses' default constructors. */
	ATypicalShooterCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	/** Server: gives JumpAbility and DodgeAbility, opens the inventory's slots and places StartingItems. */
	void GrantStartingLoadout();
	/** Server: gives the inventory the slots of the project settings; the built-in weapon is in hand from here on. */
	void OpenInventorySlots();

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	const TArray<FStartingInventoryItem>& GetStartingItems() const { return StartingItems; }

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** The muzzle of the weapon in the first person arms, where it is on screen (falls back to Muzzle without one). */
	virtual bool FindShotMuzzle(FVector& OutLocation) const override;

	UFUNCTION(BlueprintCallable, BlueprintPure)
	UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	UFUNCTION(BlueprintCallable, BlueprintPure)
	UInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
};

