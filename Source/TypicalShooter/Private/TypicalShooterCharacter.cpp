// Copyright Epic Games, Inc. All Rights Reserved.

#include "TypicalShooterCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/FirstPersonWeaponAim.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "ItemBuild/InventorySlotLayout.h"
#include "ItemBuild/ItemBuildComponent.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemBuild/ItemBuildTags.h"
#include "ItemAbilities/SlotAbilityComponent.h"
#include "ItemAbilities/SlotCoolingAbility.h"
#include "Meta/InventoryAreasComponent.h"
#include "Meta/SlotLevelsComponent.h"
#include "Movement/ItemJumpComponent.h"
#include "Movement/JumpGameplayAbility.h"
#include "Movement/MovementAttributeSet.h"
#include "Movement/CameraStateEffectsComponent.h"
#include "Movement/MovementAttributesComponent.h"
#include "Movement/SprintGameplayAbility.h"
#include "Movement/TSCharacterMovementComponent.h"
#include "PowerGrid/PowerEffectsComponent.h"
#include "PowerGrid/PowerGridComponent.h"
#include "PowerGrid/PowerSourceCharge.h"
#include "PowerGrid/PowerSourceRefillComponent.h"
#include "PowerGrid/ReceiverChargeComponent.h"
#include "PowerGrid/PowerSourcesStatusComponent.h"
#include "PowerGrid/ReceiverAbilitiesComponent.h"
#include "PowerGrid/ReceiverSlotsStatusComponent.h"
#include "UI/CombatHud/SlotHeatStatusComponent.h"
#include "TS_GAS.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/AttackInputComponent.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "Shield/ShieldComponent.h"
#include "Shooting/WeaponKickComponent.h"
#include "Stats/CharacterStatsAttributeSet.h"
#include "Stats/CharacterStatsStatusComponent.h"
#include "Shooting/HealthComponent.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "GameLoop/RebirthComponent.h"
#include "GameLoop/GameLoopRules.h"
#include "Shooting/ShotAim.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TypicalShooter.h"
#include "Shooting/HitMarkerComponent.h"
#include "Weapons/ActiveWeaponComponent.h"
#include "Weapons/WeaponAbilityComponent.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Weapons/WeaponSwitchInputComponent.h"

ATypicalShooterCharacter::ATypicalShooterCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UTSCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	// Posed even where it is not drawn (server, other clients): shots start at its weapon's muzzle.
	FirstPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh);
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	Gas = CreateDefaultSubobject<UTS_GAS>(TEXT("Ability System"));
	Gas->SetIsReplicated(true);
	Gas->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);
	AttackAttributes = CreateDefaultSubobject<UAttackAttributeSet>(TEXT("Attack Attributes"));
	StatsAttributes = CreateDefaultSubobject<UCharacterStatsAttributeSet>(TEXT("Character Stats"));
	HealthAttributes = CreateDefaultSubobject<UHealthAttributeSet>(TEXT("Health Attributes"));
	Health = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	Health->bRefillWhenDepleted = true;
	Life = CreateDefaultSubobject<UPlayerLifeComponent>(TEXT("Life"));
	Rebirth = CreateDefaultSubobject<URebirthComponent>(TEXT("Rebirth"));
	HitMarkers = CreateDefaultSubobject<UHitMarkerComponent>(TEXT("Hit Markers"));
	DamageReceiver = CreateDefaultSubobject<UGasDamageReceiverComponent>(TEXT("Damage Receiver"));
	MovementAttributeSet = CreateDefaultSubobject<UMovementAttributeSet>(TEXT("Movement Attribute Set"));
	MovementAttributes = CreateDefaultSubobject<UMovementAttributesComponent>(TEXT("Movement Attributes"));
	ActionAnims = CreateDefaultSubobject<UCharacterActionAnimComponent>(TEXT("Action Anims"));
	CameraEffects = CreateDefaultSubobject<UCameraStateEffectsComponent>(TEXT("Camera Effects"));
	JumpAbility = UJumpGameplayAbility::StaticClass();
	SprintAbility = USprintGameplayAbility::StaticClass();

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(FirstPersonCameraComponent);
	Muzzle->ComponentTags.Add(FShotAim::GetMuzzleTag());

	AttackInput = CreateDefaultSubobject<UAttackInputComponent>(TEXT("Attack Input"));
	WeaponKick = CreateDefaultSubobject<UWeaponKickComponent>(TEXT("Weapon Kick"));

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));

	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory Component"));
	InventoryAreas = CreateDefaultSubobject<UInventoryAreasComponent>(TEXT("Inventory Areas"));
	SlotLevels = CreateDefaultSubobject<USlotLevelsComponent>(TEXT("Slot Levels"));
	ItemBuilds = CreateDefaultSubobject<UItemBuildComponent>(TEXT("Item Builds"));
	SlotHeat = CreateDefaultSubobject<USlotHeatComponent>(TEXT("Slot Heat"));
	ActiveWeapon = CreateDefaultSubobject<UActiveWeaponComponent>(TEXT("Active Weapon"));
	WeaponAbility = CreateDefaultSubobject<UWeaponAbilityComponent>(TEXT("Weapon Ability"));
	WeaponSwitchInput = CreateDefaultSubobject<UWeaponSwitchInputComponent>(TEXT("Weapon Switch Input"));
	PowerGrid = CreateDefaultSubobject<UPowerGridComponent>(TEXT("Power Grid"));
	ReceiverAbilities = CreateDefaultSubobject<UReceiverAbilitiesComponent>(TEXT("Receiver Abilities"));
	PowerEffects = CreateDefaultSubobject<UPowerEffectsComponent>(TEXT("Power Effects"));
	PowerSourceRefill = CreateDefaultSubobject<UPowerSourceRefillComponent>(TEXT("Power Source Refill"));
	ReceiverCharge = CreateDefaultSubobject<UReceiverChargeComponent>(TEXT("Receiver Charge"));
	PowerSourcesStatus = CreateDefaultSubobject<UPowerSourcesStatusComponent>(TEXT("Power Sources Status"));
	ReceiverCooldowns = CreateDefaultSubobject<UReceiverCooldownsComponent>(TEXT("Receiver Cooldowns"));
	Shield = CreateDefaultSubobject<UShieldComponent>(TEXT("Shield"));
	SlotAbilities = CreateDefaultSubobject<USlotAbilityComponent>(TEXT("Slot Abilities"));
	ItemJump = CreateDefaultSubobject<UItemJumpComponent>(TEXT("Item Jump"));
	SlotHeatStatus = CreateDefaultSubobject<USlotHeatStatusComponent>(TEXT("Slot Heat Status"));
	ReceiverSlotsStatus = CreateDefaultSubobject<UReceiverSlotsStatusComponent>(TEXT("Receiver Slots Status"));
	StatsStatus = CreateDefaultSubobject<UCharacterStatsStatusComponent>(TEXT("Stats Status"));
}

void ATypicalShooterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ATypicalShooterCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ATypicalShooterCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ATypicalShooterCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ATypicalShooterCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ATypicalShooterCharacter::LookInput);

		// Attacks (actions and mapping context are generated by the component)
		AttackInput->BindInput(*EnhancedInputComponent);
		WeaponSwitchInput->BindInput(*EnhancedInputComponent);

		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: bound %d input actions"), *GetNameSafe(this), EnhancedInputComponent->GetActionEventBindings().Num());
	}
	else
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

UAbilitySystemComponent* ATypicalShooterCharacter::GetAbilitySystemComponent() const
{
	return Gas;
}

void ATypicalShooterCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	FirstPersonCameraComponent->AttachToComponent(FirstPersonMesh, FAttachmentTransformRules::KeepRelativeTransform, CameraSocket);
}

void ATypicalShooterCharacter::BeginPlay()
{
	// Before the components' BeginPlay: the power grid components apply abilities and item effects to the ASC there.
	Gas->InitAbilityActorInfo(this, this);
	Super::BeginPlay();
	AttackInput->GetPressedDelegate().AddWeakLambda(this, [this](const EAttackInputID Id) { USlotCoolingAbility::PressOverheat(*Gas, static_cast<int32>(Id)); });
	if (!GameLoopRules::ShowsFirstPersonArms(this))
	{
		// The arms have no empty-handed pose yet: in the lobby they would hold an invisible rifle (GameLoop R2).
		FirstPersonMesh->SetVisibility(false, true);
	}
	if (HasAuthority())
	{
		GrantStartingLoadout();
	}
}

void ATypicalShooterCharacter::GrantStartingLoadout()
{
	SlotAbilities->AddBasicAbility(ItemBuildTags::Item_Role_Jump, JumpAbility, static_cast<int32>(EAttackInputID::Jump));
	SlotAbilities->AddBasicAbility(ItemBuildTags::Item_Role_Dodge, DodgeAbility, static_cast<int32>(EAttackInputID::Dodge), true);
	SlotAbilities->AddBasicAbility(ItemBuildTags::Item_Role_Shield, nullptr, INDEX_NONE); // passive, there is no shield without an item
	if (SprintAbility)
	{
		Gas->GiveAbility(FGameplayAbilitySpec(SprintAbility, 1, static_cast<int32>(EAttackInputID::Sprint), this));
	}
	if (!GameLoopRules::ShouldGrantStartingItems(this))
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: the lobby gives no starting items"), *GetName());
		return;
	}
	OpenInventorySlots();
	// Receivers among the starting items grant the grenade and the shield through ReceiverAbilities (power grid R6a).
	for (const FStartingInventoryItem& Item : StartingItems)
	{
		if (!InventoryComponent->AddItem(Item.Manifest, Item.Location))
		{
			UE_LOG(LogTypicalShooter, Warning, TEXT("%s: starting item does not fit at (%d,%d)"),
				*GetName(), Item.Location.CellCoord.X, Item.Location.CellCoord.Y);
		}
	}
	// The starting loadout comes paid for: the receivers charged and the sources full again after charging the receivers
	// (power sources R10, R16).
	ReceiverCharge->CompleteReloadsNow();
	PowerSourceCharge::FillSources(*InventoryComponent);
	UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: starting loadout of %d items"), *GetName(), StartingItems.Num());
}

void ATypicalShooterCharacter::OpenInventorySlots()
{
	const UInventorySlotLayout* Layout = GetDefault<UItemBuildSettings>()->SlotLayout.LoadSynchronous();
	if (!Layout)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("%s: no slots, Slot Layout is not set in Project Settings -> Game -> Item Build"), *GetName());
		return;
	}
	InventoryComponent->SetSlots(Layout, Layout->GetStartingAreas());
	InventoryAreas->OpenSaved();
	if (WeaponCoolingAbility)
	{
		Gas->GiveAbility(FGameplayAbilitySpec(WeaponCoolingAbility, 1, static_cast<int32>(EAttackInputID::Cooling), this));
	}
	if (ShieldCoolingAbility)
	{
		Gas->GiveAbility(FGameplayAbilitySpec(ShieldCoolingAbility, 1, static_cast<int32>(EAttackInputID::Shield), this));
	}
}

void ATypicalShooterCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void ATypicalShooterCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void ATypicalShooterCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ATypicalShooterCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void ATypicalShooterCharacter::DoJumpStart()
{
	// The jump is a GAS ability (power grid R6c): the press activates it, the release ends it. Not while a screen
	// (pause menu, lobby station) holds the movement.
	if (Controller && Controller->IsMoveInputIgnored())
	{
		return;
	}
	Gas->AbilityLocalInputPressed(static_cast<int32>(EAttackInputID::Jump));
}

void ATypicalShooterCharacter::DoJumpEnd()
{
	Gas->AbilityLocalInputReleased(static_cast<int32>(EAttackInputID::Jump));
}

bool ATypicalShooterCharacter::FindShotMuzzle(FVector& OutLocation) const
{
	const USceneComponent* Weapon = FirstPersonWeaponAim::FindHeldWeapon(*FirstPersonMesh, FShotAim::GetMuzzleTag());
	if (!Weapon)
	{
		return false;
	}
	// The first person arms are posed on every machine (the server too), so the server shoots from the same point.
	OutLocation = FirstPersonWeaponAim::OnScreenMuzzle(*FirstPersonCameraComponent, GetViewRotation(),
		Weapon->GetSocketLocation(FShotAim::GetMuzzleTag()));
	return true;
}
