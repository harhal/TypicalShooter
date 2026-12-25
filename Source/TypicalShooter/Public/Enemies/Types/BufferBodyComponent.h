// What the buffer's body shows (Docs/Features/BufferBody.md R5-R7), the same on every machine. The server tells everyone
// two things: a hit that pushes the chair (its direction and damage, each machine runs the spring on its own) and the
// reaction the body is in (its link broke, it is staggered, it died).

#pragma once

#include "Components/ActorComponent.h"
#include "Enemies/Types/BufferChairSpring.h"
#include "Engine/NetSerialization.h"
#include "BufferBodyComponent.generated.h"

struct FHitResult;
struct FShotDamage;

/** The stronger one wins: a later one in the list. */
UENUM(BlueprintType)
enum class EBufferBodyReaction : uint8
{
	None,
	LinkBreak,
	Stagger,
	Death,
};

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UBufferBodyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBufferBodyComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	FBufferChairSpringSettings Rocking;

	/** Server: what the body reacts to now. */
	void SetReaction(EBufferBodyReaction NewReaction);

	UFUNCTION(BlueprintPure, Category = "Body")
	EBufferBodyReaction GetReaction() const { return Reaction; }

	const FBufferChairSpring& GetChair() const { return Chair; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);

	/** Direction in the world. A lost one only costs a swing. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPushChair(FVector_NetQuantizeNormal Direction, float Damage);

	UPROPERTY(Replicated)
	EBufferBodyReaction Reaction = EBufferBodyReaction::None;

	FBufferChairSpring Chair;
};
