// A beam from an enemy to the other end of its telegraph (the hacker's channel, the buffer's link; enemy tactics R16,
// R17, R22): a thin glowing bar drawn on every machine while the owner's telegraph is of one of Kinds and has a target.
// Not replicated itself - it follows the replicated telegraph.

#pragma once

#include "Components/ActorComponent.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "UI/Style/HudStyleSettings.h"
#include "EnemyBeamComponent.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyBeamComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyBeamComponent();

	/** Telegraphs that show the beam. */
	UPROPERTY(EditAnywhere, Category = "Beam")
	TArray<EEnemyTelegraphKind> Kinds = {EEnemyTelegraphKind::Channel};

	/** Where the beam starts, relative to the owner. */
	UPROPERTY(EditAnywhere, Category = "Beam")
	FVector StartOffset = FVector(0.f, 0.f, 60.f);

	UPROPERTY(EditAnywhere, Category = "Beam", meta = (ClampMin = "0.5", Units = "cm"))
	float Width = 4.f;

	UPROPERTY(EditAnywhere, Category = "Beam")
	EHudColor Color = EHudColor::Danger;

	UStaticMeshComponent* GetBeamMesh() const { return Beam; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void HandleTelegraphChanged();
	AActor* GetBeamTarget() const;
	void UpdateBeam() const;

	UPROPERTY(Transient)
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeamMaterial;
};
