// A wave along the floor (the centaur's slam, BossCentaur R7): it runs out from where it started in a wide sector, hurts every player
// once whose feet are low enough when it passes - a jump clears it - and does not get past pillars, walls and cover. The server
// hurts; every machine sees the same wave, it is counted from the time it started.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EnemyShockwave.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/** The moving front of a wave between two moments. */
struct FEnemyShockwaveStep
{
	FVector Origin = FVector::ZeroVector;
	FVector Forward = FVector::ForwardVector;
	float HalfAngle = 0.f;
	float From = 0.f;
	float To = 0.f;
	/** The band behind the front that hurts, and how high it does. */
	float Thickness = 0.f;
	float Height = 0.f;
};

namespace EnemyShockwaves
{
	/** Does the front pass a body with these feet and radius during Step. */
	TYPICALSHOOTER_API bool Touches(const FEnemyShockwaveStep& Step, const FVector& Feet, float Radius);
}

UCLASS()
class TYPICALSHOOTER_API AEnemyShockwave : public AActor
{
	GENERATED_BODY()

public:
	AEnemyShockwave();

	/** Half of the sector it runs out in, from its +X. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave", meta = (ClampMin = "0", ClampMax = "180", Units = "Degrees"))
	float HalfAngle = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float Speed = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave", meta = (ClampMin = "0", Units = "cm"))
	float MaxDistance = 0.f;

	/** Feet higher than this over the floor clear it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave", meta = (ClampMin = "0", Units = "cm"))
	float Height = 0.f;

	/** The band behind its front that hurts. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave", meta = (ClampMin = "0", Units = "cm"))
	float Thickness = 0.f;

	/** Physical damage at level 1 (the enemy level scales it like shots). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave", meta = (ClampMin = "0"))
	float Damage = 0.f;

	/** Grey box: the front is this many blocks in a row. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave|Look", meta = (ClampMin = "1"))
	int32 Blocks = 1;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave|Look")
	FLinearColor Color = FLinearColor::Black;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Shockwave|Look", meta = (ClampMin = "0"))
	float Glow = 0.f;

	/** Server: runs out from Floor towards Yaw; Source is unhurt and does not stop it. */
	static AEnemyShockwave* Launch(TSubclassOf<AEnemyShockwave> Class, class AEnemyCharacter& Source, const FVector& Floor, float Yaw);

	/** How far its front is. */
	UFUNCTION(BlueprintPure, Category = "Shockwave")
	float GetFront() const;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

private:
	/** The wave goes out with whoever sent it (R25). */
	void HandleSourceDied(class AEnemyCharacter* Dead);
	double GetServerTime() const;
	void HurtPlayers(float From, float To);
	/** Nothing of the level between its start and Point. */
	bool Reaches(const FVector& Point) const;
	void BuildBlocks();
	void PlaceBlocks() const;

	/** Server world time it started. */
	UPROPERTY(Replicated)
	double StartTime = 0.0;

	/** What it comes from: the traces ignore it. */
	UPROPERTY(Replicated)
	TObjectPtr<AActor> Source;

	float ScaledDamage = 0.f;
	float LastFront = 0.f;
	TSet<TWeakObjectPtr<AActor>> Hurt;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BlockMeshes;
};
