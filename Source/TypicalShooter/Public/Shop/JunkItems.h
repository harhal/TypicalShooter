// Junk (LevelStructures R7, LootGeneration R18): what a shop takes for its goods. One item = one unit. The junk items are
// UItemDefinition assets (UGameItemSettings::Junk, GameItems::MakeJunk).

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemManifest.h"
#include "ItemFragment.h"
#include "JunkItems.generated.h"

class UInventoryItem;

UENUM(BlueprintType)
enum class EJunkKind : uint8
{
	Chrome,
	Sulfur,
	/** A bottle of it, like the ichor. */
	Blood,
	Bone,
	Ichor,
	/** Powers mechanisms and items too. */
	Battery,
	/** Powers mechanisms too. */
	Soul,
	Count UMETA(Hidden),
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FJunk_ItemFragment : public FItemFragment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Fragment")
	EJunkKind Kind = EJunkKind::Chrome;
};

/** How often a junk kind is found and asked for. */
struct FJunkKindOdds
{
	EJunkKind Kind = EJunkKind::Chrome;
	float Weight = 1.f;
	/** At most one in a price and never alone in it: a battery, a soul (LootGeneration R18). */
	bool bRare = false;
};

namespace JunkItems
{
	constexpr int32 KindCount = static_cast<int32>(EJunkKind::Count);

	TYPICALSHOOTER_API FText GetKindName(EJunkKind Kind);

	/** The junk kind of Item; unset for anything else. */
	TYPICALSHOOTER_API TOptional<EJunkKind> GetKind(const UInventoryItem* Item);

	/** Index into Kinds by weight, of the allowed ones; INDEX_NONE if there are none. One roll of Random. */
	int32 PickIndex(TConstArrayView<FJunkKindOdds> Kinds, FRandomStream& Random, TFunctionRef<bool(const FJunkKindOdds&)> IsAllowed);
}
