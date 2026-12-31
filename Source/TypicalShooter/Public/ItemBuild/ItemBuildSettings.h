// The numbers items are described with - name, format, limits (ItemUpgrades R9): Project Settings -> Game -> Item Build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "ItemBuildSettings.generated.h"

class UInventorySlotLayout;
class UTexture2D;

/** One property an item may have. */
USTRUCT()
struct TYPICALSHOOTER_API FItemPropertyInfo
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Property", meta = (Categories = "Item.Property"))
	FGameplayTag Property;

	UPROPERTY(Config, EditAnywhere, Category = "Property")
	FText Name;

	/** How the value is written, {0} = the number: "{0}/s". */
	UPROPERTY(Config, EditAnywhere, Category = "Property")
	FText ValueFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Property", meta = (ClampMin = 0))
	int32 FractionDigits = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Property")
	float Min = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Property")
	bool bHasMax = false;

	UPROPERTY(Config, EditAnywhere, Category = "Property", meta = (EditCondition = "bHasMax"))
	float Max = 0.f;

	/** The item panel shows it only when something in the build has changed it. */
	UPROPERTY(Config, EditAnywhere, Category = "Property")
	bool bMinor = false;

	float Clamp(float Value) const;
	FText Format(float Value) const;
	/** Value with no more digits than Format writes. */
	float Round(float Value) const;
};

/** How what a port takes is shown: at the port, at the places for upgrades. */
USTRUCT()
struct TYPICALSHOOTER_API FItemTagLook
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FText Name;

	UPROPERTY(Config, EditAnywhere, Category = "Look")
	FLinearColor Color = FLinearColor::White;

	/** White, it takes the colour. */
	UPROPERTY(Config, EditAnywhere, Category = "Look")
	TSoftObjectPtr<UTexture2D> Icon;
};

USTRUCT()
struct TYPICALSHOOTER_API FItemRoleInfo : public FItemTagLook
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Role", meta = (Categories = "Item.Role"))
	FGameplayTag Role;
};

/** A kind of items a port may take for the base's ability (R54). */
USTRUCT()
struct TYPICALSHOOTER_API FItemKindInfo : public FItemTagLook
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Kind", meta = (Categories = "Item.Kind"))
	FGameplayTag Kind;
};

/** What an item or its damage can do besides the numbers (R9), in words. */
USTRUCT()
struct TYPICALSHOOTER_API FItemTraitInfo
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Trait", meta = (Categories = "Item.Trait,Damage.Trait"))
	FGameplayTag Trait;

	UPROPERTY(Config, EditAnywhere, Category = "Trait")
	FText Name;
};

/** The words for where a number comes from (R39). */
USTRUCT()
struct TYPICALSHOOTER_API FItemPartTexts
{
	GENERATED_BODY()

	/** {0} = the giver, {1} = the part. */
	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	FText Part;

	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	FText Separator;

	/** The item's own number. */
	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	FText Own;

	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	FText Slot;

	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	FText Rule;

	UPROPERTY(Config, EditAnywhere, Category = "Parts")
	FText Limit;
};

/** The overheat (ItemUpgrades R20a): a jammed slot cools down, and a press of its cooling button in the window drops the heat. */
USTRUCT()
struct TYPICALSHOOTER_API FSlotOverheat
{
	GENERATED_BODY()

	/** The window opens when the heat falls to this share of the limit... */
	UPROPERTY(Config, EditAnywhere, Category = "Overheat", meta = (ClampMin = 0, ClampMax = 1))
	float From = 0.f;

	/** ... and closes at this one. */
	UPROPERTY(Config, EditAnywhere, Category = "Overheat", meta = (ClampMin = 0, ClampMax = 1))
	float To = 0.f;

	/** Share of the limit the heat drops by. */
	UPROPERTY(Config, EditAnywhere, Category = "Overheat", meta = (ClampMin = 0, ClampMax = 1))
	float Loss = 0.f;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Item Build"))
class TYPICALSHOOTER_API UItemBuildSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	UPROPERTY(Config, EditAnywhere, Category = "Properties", meta = (TitleProperty = "Property"))
	TArray<FItemPropertyInfo> Properties;

	UPROPERTY(Config, EditAnywhere, Category = "Properties")
	FItemPartTexts PartTexts;

	UPROPERTY(Config, EditAnywhere, Category = "Roles", meta = (TitleProperty = "Role"))
	TArray<FItemRoleInfo> Roles;

	UPROPERTY(Config, EditAnywhere, Category = "Roles", meta = (TitleProperty = "Kind"))
	TArray<FItemKindInfo> Kinds;

	UPROPERTY(Config, EditAnywhere, Category = "Traits", meta = (TitleProperty = "Trait"))
	TArray<FItemTraitInfo> Traits;

	/** Longest chain of upgrades counted from the item in a slot (R7). */
	UPROPERTY(Config, EditAnywhere, Category = "Upgrades", meta = (ClampMin = 1))
	int32 MaxUpgradeDepth = 1;

	/** Slots and areas of the character's inventory (R1). */
	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	TSoftObjectPtr<UInventorySlotLayout> SlotLayout;

	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	FSlotOverheat Overheat;

	/** Null for a tag nobody described. */
	const FItemPropertyInfo* FindProperty(const FGameplayTag& Property) const;
	const FItemRoleInfo* FindRole(const FGameplayTag& Role) const;
	/** Of a role or a kind of items; null for a tag nobody described. */
	const FItemTagLook* FindLook(const FGameplayTag& RoleOrKind) const;
	const FItemTraitInfo* FindTrait(const FGameplayTag& Trait) const;
	/** Value within the property's limits; as is for a tag nobody described. */
	float ClampValue(const FGameplayTag& Property, float Value) const;
};
