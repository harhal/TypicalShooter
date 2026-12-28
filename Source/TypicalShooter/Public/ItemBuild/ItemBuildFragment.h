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

	/** Face after Rotation clockwise 60-degree steps. */
	EHexFace GetFace(const int32 Rotation) const { return HexFaces::FromIndex(static_cast<int32>(Face) + Rotation); }
};

/** The item as a base: its own numbers, traits and ports. */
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

	const FItemOwnProperty* FindProperty(const FGameplayTag& Property) const;
	/** Port on Face of the item turned by Rotation; null if the face has none. */
	const FItemPort* FindPort(EHexFace Face, int32 Rotation) const;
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
