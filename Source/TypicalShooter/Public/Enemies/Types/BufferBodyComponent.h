// What the buffer's body shows (Docs/Features/BufferBody.md R2, R5-R8), the same on every machine: the clip for now, the
// rocking chair on top of it, the parts that move with its bones and the screens of the link. The server tells everyone
// two things: a hit that pushes the chair (its direction and damage, each machine runs the spring on its own) and the
// reaction the body is in (its link broke, it is staggered, it died).

#pragma once

#include "Animation/BoneOffsets.h"
#include "Components/ActorComponent.h"
#include "Enemies/Types/BufferBodyAnimation.h"
#include "Enemies/Types/BufferChairSpring.h"
#include "Engine/NetSerialization.h"
#include "BufferBodyComponent.generated.h"

class UEnemyTelegraphComponent;
class USkeletalMeshComponent;
struct FHitResult;
struct FShotDamage;

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UBufferBodyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBufferBodyComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	FBufferChairSpringSettings Rocking;

	/** Turned by the chair's lean. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	FName ChairBone;

	/** Late behind the chair: the head, the hanging leg, the tail. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	TArray<FName> FollowerBones;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	FBufferBodyClips Clips;

	/** From this ground speed on it flies, cm/s. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float FlySpeed = 0.f;

	/** Crossfade between clips, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "0", Units = "s"))
	float BlendTime = 0.f;

	/** Parts of the body with this component tag show only while the link holds (the holographic screens). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	FName LinkPartsTag;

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

	/** The body's other parts take the bones of its mesh. */
	void GatherParts();
	bool IsLinked() const;
	void UpdateLinkParts() const;
	void Animate();
	TArray<FBoneOffset> GetBoneOffsets() const;

	FBufferChairSpring Chair;
	FBufferBodyAnimation Animation;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Mesh;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USkeletalMeshComponent>> LinkParts;

	UPROPERTY(Transient)
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;
};
