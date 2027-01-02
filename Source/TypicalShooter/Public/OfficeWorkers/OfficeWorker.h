// A person of the office in the background (OfficeWorkers R3, R10-R12, R18, R19): the server picks the look and the activity,
// every machine puts the parts on. Decor: no health, but it stops players, enemies, shots and looks like a cover does.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OfficeWorkers/OfficeWorkerLook.h"
#include "OfficeWorker.generated.h"

class UCapsuleComponent;
class UOfficeWorkerActivity;
class UOfficeWorkerKit;
class USkeletalMeshComponent;

UCLASS(Abstract, Blueprintable)
class TYPICALSHOOTER_API AOfficeWorker : public AActor
{
	GENERATED_BODY()

public:
	AOfficeWorker();

	/** The server picks the look anew: the parts set by hand stay, the rest comes from the seed. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Office Worker")
	void PickLook(int32 WithSeed);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Office Worker")
	void SetActivity(UOfficeWorkerActivity* NewActivity);

	UFUNCTION(BlueprintPure, Category = "Office Worker")
	const FOfficeWorkerLook& GetLook() const { return Look; }

	/** The inserts of the neck implant glow on every machine; matt by default (R25). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Office Worker")
	void SetNeckGlowing(bool bGlowing);

	UFUNCTION(BlueprintPure, Category = "Office Worker")
	bool IsNeckGlowing() const { return bNeckGlowing; }

	/** Somebody leads them by the collar: they walk and stand so on every machine (TieParasite R5a). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Office Worker")
	void SetLed(bool bNowLed);

	UFUNCTION(BlueprintPure, Category = "Office Worker")
	bool IsLed() const { return bLed; }

	/** What the worker does now; the animation blueprint asks. */
	UFUNCTION(BlueprintPure, Category = "Office Worker")
	UOfficeWorkerActivity* GetActivity() const { return Activity; }

	const UOfficeWorkerKit* GetKit() const { return Kit; }

	/** The circle they appear and vanish in. */
	class UMaterializationComponent* GetMaterialization() const { return Materialization; }

	/** The mesh of a slot; the parts follow the pose of the body. */
	UFUNCTION(BlueprintPure, Category = "Office Worker")
	USkeletalMeshComponent* GetPartMesh(EOfficeWorkerSlot Slot) const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Look();

	UFUNCTION()
	void OnRep_NeckGlowing();

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<UMaterializationComponent> Materialization;

	/** What stops everybody. */
	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<UCapsuleComponent> Obstacle;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> Hair;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> Beard;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> Glasses;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> Accessory;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> NeckImplant;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> HeadImplant;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> EyeImplant;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> JawImplant;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> ArmImplant;

	UPROPERTY(VisibleAnywhere, Category = "Office Worker")
	TObjectPtr<USkeletalMeshComponent> LegImplant;

	/** The parts to choose from; required. */
	UPROPERTY(EditAnywhere, Category = "Office Worker")
	TObjectPtr<UOfficeWorkerKit> Kit;

	/** Parts chosen by hand, by their names in the kit; None = without this part. The other slots are random (R10). */
	UPROPERTY(EditAnywhere, Category = "Office Worker")
	TMap<EOfficeWorkerSlot, FName> HandSet;

	/** 0 = another look every time. */
	UPROPERTY(EditAnywhere, Category = "Office Worker")
	int32 Seed = 0;

	UPROPERTY(EditAnywhere, Replicated, Category = "Office Worker")
	TObjectPtr<UOfficeWorkerActivity> Activity;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_Look, Category = "Office Worker")
	FOfficeWorkerLook Look;

	UPROPERTY(VisibleInstanceOnly, ReplicatedUsing = OnRep_NeckGlowing, Category = "Office Worker")
	bool bNeckGlowing = false;

	UPROPERTY(VisibleInstanceOnly, Replicated, Category = "Office Worker")
	bool bLed = false;
};
