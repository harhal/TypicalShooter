// Test-only listener of the buffer's body: remembers what it was told, as its animation blueprint would.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "BufferBodyListener.generated.h"

UCLASS()
class UBufferBodyListener : public UObject
{
	GENERATED_BODY()

public:
	TArray<EBufferBodyReaction> Reactions;
	TArray<bool> Instants;
	TArray<FVector> Hits;
	TArray<float> Damages;

	void Listen(UBufferBodyComponent& Body)
	{
		Body.OnReactionChanged.AddUniqueDynamic(this, &UBufferBodyListener::HandleReaction);
		Body.OnHit.AddUniqueDynamic(this, &UBufferBodyListener::HandleHit);
	}

private:
	UFUNCTION()
	void HandleReaction(const EBufferBodyReaction NewReaction, const bool bInstant)
	{
		Reactions.Add(NewReaction);
		Instants.Add(bInstant);
	}

	UFUNCTION()
	void HandleHit(const FVector Direction, const float Damage)
	{
		Hits.Add(Direction);
		Damages.Add(Damage);
	}
};
