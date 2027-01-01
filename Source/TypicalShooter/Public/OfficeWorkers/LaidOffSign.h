// What lights up over an office worker who is gone (TieParasite R9b): a line of text that looks at the player, on every machine. The text, its
// colour and how long it stays are set in the blueprint.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LaidOffSign.generated.h"

class UTextRenderComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API ALaidOffSign : public AActor
{
	GENERATED_BODY()

public:
	ALaidOffSign();

	virtual void Tick(float DeltaSeconds) override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

private:
	UPROPERTY(VisibleAnywhere, Category = "Laid Off")
	TObjectPtr<UTextRenderComponent> Text;
};
