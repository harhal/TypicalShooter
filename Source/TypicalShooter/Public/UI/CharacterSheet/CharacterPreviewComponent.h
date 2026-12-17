// Picture of the character for the inventory screen (InventoryUI R-S4): a scene capture in front of the owner that sees
// only the owner (the body other players see, weapon in hand) with its own lights, into a small pixelated target.
// Exists only while the screen is open: the screen creates and destroys it, only on the local client.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "CharacterPreviewComponent.generated.h"

class ACharacter;
class UPointLightComponent;

UCLASS()
class TYPICALSHOOTER_API UCharacterPreviewComponent : public USceneCaptureComponent2D
{
	GENERATED_BODY()

public:
	UCharacterPreviewComponent();

	/** Starts a preview of Character into a target of TargetSize pixels. */
	static UCharacterPreviewComponent* Open(ACharacter& Character, const FIntPoint& TargetSize);

	/** Destroys the component with its lights and gives the body its own lighting back. */
	void Close();

	/** The lights of the preview shine only on this lighting channel, shared with the body while open. */
	static constexpr int32 LightingChannel = 2;

	/** Distance in front of the body's middle, cm. */
	static constexpr float Distance = 260.f;

private:
	void AddLight(const FVector& Offset, float Intensity, const FLinearColor& Color);
	void SetBodyLit(bool bLit) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lights;
};
