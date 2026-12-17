// A straight laser between two power-linked objects (TileStates R36-R39): a thin glowing bar, cyan while power flows, gold
// while it does not; walls hide it. A local, never replicated actor: whoever shows it spawns it on its own machine.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UI/Style/HudStyleSettings.h"
#include "LevelPowerBeam.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS(NotPlaceable)
class TYPICALSHOOTER_API ALevelPowerBeam : public AActor
{
	GENERATED_BODY()

public:
	ALevelPowerBeam();

	void Show(const FVector& InStart, const FVector& InEnd, bool bPowering);

	const FVector& GetStart() const { return Start; }
	const FVector& GetEnd() const { return End; }
	EHudColor GetColor() const { return Color; }
	UStaticMeshComponent* GetBar() const { return Bar; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Beam")
	TObjectPtr<UStaticMeshComponent> Bar;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	EHudColor Color = EHudColor::Interactive;

	static constexpr float Width = 4.f;
	static constexpr float Glow = 6.f;
};
