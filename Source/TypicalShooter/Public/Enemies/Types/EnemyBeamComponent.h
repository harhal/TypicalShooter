// A beam from an enemy to the other end of its telegraph (the hacker's channel, the buffer's link; enemy tactics R16,
// R17, R22): a thin glowing bar drawn on every machine while the owner's telegraph is of one of Kinds and has a target.
// Not replicated itself - it follows the replicated telegraph.

#pragma once

#include "Components/ActorComponent.h"
#include "Enemies/Types/EnemyLook.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "UI/Style/HudStyleSettings.h"
#include "EnemyBeamComponent.generated.h"

class UMaterialInterface;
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
	FVector StartOffset = FVector::ZeroVector;

	/** The beam starts at this bone of the owner's body instead; none: at StartOffset. */
	UPROPERTY(EditAnywhere, Category = "Beam")
	FName StartBone;

	UPROPERTY(EditAnywhere, Category = "Beam", meta = (ClampMin = "0.5", Units = "cm"))
	float Width = 1.f;

	/** The mesh stretched from end to end, along its Z axis. */
	UPROPERTY(EditAnywhere, Category = "Beam")
	EEnemyLookShape Shape = EEnemyLookShape::Cube;

	/** What the beam is drawn with, colours included; none: a glowing bar of Color. */
	UPROPERTY(EditAnywhere, Category = "Beam")
	TObjectPtr<UMaterialInterface> Material;

	UPROPERTY(EditAnywhere, Category = "Beam")
	EHudColor Color = EHudColor::Danger;

	/** Times the glow all beams share (Enemy Look settings); less keeps a light colour from burning out to white. */
	UPROPERTY(EditAnywhere, Category = "Beam", meta = (ClampMin = "0"))
	float GlowScale = 1.f;

	UStaticMeshComponent* GetBeamMesh() const { return Beam; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void HandleTelegraphChanged();
	AActor* GetBeamTarget() const;
	void UpdateBeam() const;
	FVector GetBeamStart() const;

	UPROPERTY(Transient)
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Beam;
};
