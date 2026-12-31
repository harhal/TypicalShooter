// Item fragment of the base / upgrade system: the roles an item fits, what it is for the upgrades at its ports, and what it
// gives as an upgrade itself (ItemUpgrades R1, R5, R6, R10-R13). Rockets do all of it: they upgrade a weapon and take batteries.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"
#include "Hex/HexFaces.h"
#include "ItemBuild/ItemBehavior.h"
#include "ItemFragment.h"
#include "StructUtils/InstancedStruct.h"
#include "ItemBuildFragment.generated.h"

class UGameplayAbility;

/** An item's own number: never leaves the item (R10). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemOwnProperty
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	float Value = 0.f;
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

	/** Traits added to the base's and removed from them; removed ones win, whoever added them (R14). A removed parent tag
	 *  removes its children. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Damage.Trait,Item.Trait"))
	FInheritedTagContainer Traits;

	/** Behaviours the base has instead of its own (R11). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (ExcludeBaseStruct))
	TArray<TInstancedStruct<FItemBehavior>> Replacements;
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

/** A face that takes upgrades of one role (R5) or holds items of one tag for the ability to absorb (R54). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemPort
{
	GENERATED_BODY()

	/** Face of the unrotated item. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	EHexFace Face = EHexFace::Right;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Role"))
	FGameplayTag Role;

	/** Instead of a role: what the item at the port is (ItemTags). It gives the base nothing by itself, see UItemAbility::AbsorbItem. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Kind"))
	FGameplayTag Resource;

	/** Properties the port takes in another way; the others come as they are. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Property"))
	TArray<FItemPortRule> Rules;

	/** The base's values of these properties are added to the upgrade's own ones, if it has them (R47). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Property"))
	FGameplayTagContainer Gives;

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

/** What the item gives the base it upgrades. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemUpgradeContribution : public FItemContribution
{
	GENERATED_BODY()

	/** Given at ports of these roles; nowhere if the list is empty (R6). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Role"))
	FGameplayTagContainer Roles;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FItemBuild_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	/** The slots the item works in and the ports it fits: any of them (R1, R6). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Item.Role"))
	FGameplayTagContainer Roles;

	/** What the item does in its slot, a UItemAbility; null for an item that only upgrades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	TSubclassOf<UGameplayAbility> Ability;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Property"))
	TArray<FItemOwnProperty> Properties;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (Categories = "Damage.Trait,Item.Trait"))
	FGameplayTagContainer Traits;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build", meta = (TitleProperty = "Role"))
	TArray<FItemPort> Ports;

	/** What the item gives itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	TArray<FItemBaseRule> Rules;

	/** What the item gives the base it upgrades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Build")
	TArray<FItemUpgradeContribution> Contributions;

	/** False for no role at all. */
	bool HasRole(const FGameplayTag& Role) const { return Roles.HasTagExact(Role); }
	const FItemOwnProperty* FindProperty(const FGameplayTag& Property) const;
	/** Port on Face of the item turned by Rotation; null if the face has none. */
	const FItemPort* FindPort(EHexFace Face, int32 Rotation) const;

#if WITH_EDITOR
	virtual void FindProblems(const FInventoryItemManifest& Item, TArray<FString>& Out) const override;
#endif
};
