// Item fragments of the base / upgrade system: what an item is for the upgrades at its ports, and what it gives as an
// upgrade itself (ItemUpgrades R5, R6, R10, R11). An item may have both: rockets upgrade a weapon and take batteries.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Hex/HexFaces.h"
#include "ItemFragment.h"
#include "ItemBuildFragment.generated.h"

/** An item's own number: never leaves the item (R10). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemOwnProperty
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float Value = 0.f;

	/** The base's value of the property is added; nothing is added for an item that upgrades nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	bool bInheritsFromBase = false;
};

UENUM(BlueprintType)
enum class EItemContributionKind : uint8
{
	/** Added to the value. */
	Add,
	/** Share of the value with everything added, 0.25 = +25 %; shares add up. */
	Share,
};

/** One number given to the base. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemPropertyChange
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	EItemContributionKind Kind = EItemContributionKind::Add;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float Value = 0.f;
};

/** Holds while the item's own property is at least Minimum. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemCondition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float Minimum = 0.f;
};

/** What the base gets while every condition holds; without conditions, always (R11). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemContribution
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Property"))
	TArray<FItemCondition> Conditions;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Property"))
	TArray<FItemPropertyChange> Changes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Trait"))
	FGameplayTagContainer AddedTraits;

	/** Wins over any added trait (R14). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Trait"))
	FGameplayTagContainer DisabledTraits;
};

/** How a port takes one property of its upgrades, instead of adding it as it is (R12). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemPortRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	/** 0 = the port does not take the property. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float Multiplier = 1.f;

	/** The base's property that changes instead; empty = the same one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag Target;
};

/** A face that takes upgrades of one role (R5). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemPort
{
	GENERATED_BODY()

	/** Face of the unrotated item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	EHexFace Face = EHexFace::Right;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Role"))
	FGameplayTag Role;

	/** Properties the port takes in another way; the others come as they are. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Property"))
	TArray<FItemPortRule> Rules;

	/** Face after Rotation clockwise 60-degree steps. */
	EHexFace GetFace(const int32 Rotation) const { return HexFaces::FromIndex(static_cast<int32>(Face) + Rotation); }
};

/** What the base gives itself, "+5 damage for every 100 power over 100" (R13). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemBaseRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	FItemContribution Contribution;

	/** The numbers count once per every full Step of this property over From; empty = once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag PerProperty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float From = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float Step = 1.f;
};

/** The item as a base: its own numbers, traits, ports and rules. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemBase_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Property"))
	TArray<FItemOwnProperty> Properties;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Trait"))
	FGameplayTagContainer Traits;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Role"))
	TArray<FItemPort> Ports;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	TArray<FItemBaseRule> Rules;

	const FItemOwnProperty* FindProperty(const FGameplayTag& Property) const;
	/** Port on Face of the item turned by Rotation; null if the face has none. */
	const FItemPort* FindPort(EHexFace Face, int32 Rotation) const;
};

/** The item as an upgrade: the ports it fits and what it gives there. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemUpgrade_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Role"))
	FGameplayTag Role;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	TArray<FItemContribution> Contributions;
};
