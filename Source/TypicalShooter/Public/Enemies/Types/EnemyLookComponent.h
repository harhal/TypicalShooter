// Builds an enemy's grey box look (enemy tactics R20): one static mesh per FEnemyLookPart, attached to the owner's root
// (the capsule) or, for a part with a Bone, to that bone of the owner's body mesh, in MI_LevelTheme_Lit tinted with the body or accent colour. Not replicated: every machine builds it from
// the class defaults, and the owner switches groups from its own replicated state. Nothing is built on a dedicated server.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Enemies/Types/EnemyLook.h"
#include "EnemyLookComponent.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class USkeletalMeshComponent;

UCLASS(ClassGroup = (Enemy), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyLookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FEnemyLook Look;

	/** Paints the owner's body mesh (BP_Enemy's mannequin) in the body colour, so it reads like the grey box types. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	bool bTintBodyMesh = true;

	/** Shows / hides the parts of Group (kept for parts built later). */
	UFUNCTION(BlueprintCallable, Category = "Look")
	void SetGroupVisible(FName Group, bool bVisible);

	/** Multiplies the glow of Group's parts (1 = as authored). */
	UFUNCTION(BlueprintCallable, Category = "Look")
	void SetGroupGlow(FName Group, float Scale);

	bool IsGroupVisible(FName Group) const { return !HiddenGroups.Contains(Group); }

	float GetGroupGlow(FName Group) const;

	/** The built parts, in Look.Parts order (empty before BeginPlay and on a dedicated server). */
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetPartMeshes() const { return PartMeshes; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UStaticMeshComponent* BuildPart(const FEnemyLookPart& Part, UMaterialInterface* Material);
	void TintBodyMesh(UMaterialInterface& Material);
	/** The owner's body mesh when it has Bone, with the bone's reference pose transform relative to the capsule. */
	USkeletalMeshComponent* FindBone(FName Bone, FTransform& OutBoneOnCapsule) const;
	void ApplyPart(int32 Index) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PartMeshes;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> PartMaterials;

	TSet<FName> HiddenGroups;
	TMap<FName, float> GroupGlows;
};
