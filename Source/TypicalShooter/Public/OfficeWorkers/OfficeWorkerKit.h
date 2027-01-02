// The parts office workers are put together from, and the rules of what goes with what (OfficeWorkers R1, R2, R7-R9, R20-R22).
// All of it is set by hand in the asset; OfficeWorkerLooks::Pick makes a look out of it.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "OfficeWorkers/OfficeWorkerLook.h"
#include "OfficeWorkerKit.generated.h"

class USkeletalMesh;

UENUM(BlueprintType, meta = (Bitflags))
enum class EOfficeWorkerGroup : uint8
{
	Male,
	Female,
	Universal
};

/** A part of any slot. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerPart
{
	GENERATED_BODY()

	/** The name looks, forbidden pairs and hand set workers use; unique in the kit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** How often it is picked beside the others of its slot; 0 = only by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = "0"))
	float Weight = 1.f;

	/** The morph the other parts take while this one is worn (the shape of the head, the hair under a hat, the hand inside a mechanical one, the sleeve rolled up above it); None = no morph. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName MorphOfOthers;
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerBody : public FOfficeWorkerPart
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	EOfficeWorkerGroup Group = EOfficeWorkerGroup::Universal;

	/** The complexion of the kit its face is made for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FName Complexion;

	/** Scale of the whole worker: the bones are the same for everybody, the height is not (R5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (ClampMin = "0"))
	float Scale = 1.f;
};

/** A part put on a body. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerWearable : public FOfficeWorkerPart
{
	GENERATED_BODY()

	/** The groups of bodies that wear it (R7). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part", meta = (Bitmask, BitmaskEnum = "/Script/TypicalShooter.EOfficeWorkerGroup"))
	int32 BodyGroups = 0;

	/** Only for these bodies; empty = for every body of the groups. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TArray<FName> OnlyBodies;

	/** Only for bodies of these complexions (coily or straight hair); empty = of any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TArray<FName> OnlyComplexions;
};

/** The colours that go with the features of a face: the skin does not change apart from them (R9). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerComplexion
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Complexion")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Complexion")
	TArray<FLinearColor> SkinTones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Complexion")
	TArray<FLinearColor> HairColors;
};

/** Two parts of different slots that are never picked together (R8). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerForbiddenPair
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pair")
	FName First;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pair")
	FName Second;
};

/** Colours of the clothes that go together. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerClothes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes")
	FLinearColor Shirt = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes")
	FLinearColor Trousers = FLinearColor::White;

	/** The cardigan or the vest over the shirt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes")
	FLinearColor SecondLayer = FLinearColor::White;
};

/** The colour parameters of the materials of the parts. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerColorParameters
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parameters")
	FName Hair;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parameters")
	FName Skin;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parameters")
	FName Shirt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parameters")
	FName Trousers;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parameters")
	FName SecondLayer;
};

/** What something put on the neck implant needs (R20, R25). */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerNeck
{
	GENERATED_BODY()

	/** The socket of every body at the front of the neck implant: X away from the neck, Z up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neck")
	FName PortSocket;

	/** The scalar parameter of the implant's material that lights its inserts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neck")
	FName GlowParameter;

	/** How strongly the inserts glow when they do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Neck", meta = (ClampMin = "0"))
	float Glow = 0.f;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UOfficeWorkerKit : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerBody> Bodies;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> Hair;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> Beards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> Glasses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> Accessories;

	/** Every worker has one of these (R20). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> NeckImplants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> HeadImplants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> EyeImplants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> JawImplants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> ArmImplants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerWearable> LegImplants;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Implants")
	FOfficeWorkerNeck Neck;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	TArray<FOfficeWorkerForbiddenPair> ForbiddenPairs;

	/** Chances to go without the part, for a body that could wear one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0", ClampMax = "1"))
	float NoBeardChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0", ClampMax = "1"))
	float NoGlassesChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0", ClampMax = "1"))
	float NoAccessoryChance = 0.f;

	/** Chance to have no implant but the one on the neck (R22). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0", ClampMax = "1"))
	float NoImplantChance = 0.f;

	/** Chance of a second implant, in another place, for those who have one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0", ClampMax = "1"))
	float SecondImplantChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palettes", meta = (TitleProperty = "Name"))
	TArray<FOfficeWorkerComplexion> Complexions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palettes")
	TArray<FOfficeWorkerClothes> Clothes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Palettes")
	FOfficeWorkerColorParameters ColorParameters;

	const FOfficeWorkerBody* FindBody(FName Name) const;

	/** The complexion of a body; nullptr for an unknown body or one without a complexion. */
	const FOfficeWorkerComplexion* FindComplexionOf(FName BodyName) const;

	/** nullptr for None, an unknown name or a part of another slot. */
	const FOfficeWorkerPart* FindPart(EOfficeWorkerSlot Slot, FName Name) const;

	/** The parts of a slot that is worn on the body; empty for the body itself. */
	const TArray<FOfficeWorkerWearable>& GetWearables(EOfficeWorkerSlot Slot) const;

	/** False if the rules keep the two parts apart: a forbidden pair, or a body that does not wear it. */
	bool GoTogether(EOfficeWorkerSlot SlotA, FName A, EOfficeWorkerSlot SlotB, FName B) const;

	/** Human-readable problems of the kit; empty = usable. */
	TArray<FString> FindProblems() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
