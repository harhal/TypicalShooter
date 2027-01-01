// A fuel tank on an enemy's body (BossCentaur R13-R15): a body part with health of its own. Shots that hit it wound the enemy (with
// the weak spot attached to it) and use the tank up; an empty tank explodes once: the enemy loses a share of its full health past
// any armour, and everybody near is hurt. What is left takes no shots. Inside are NeoPlasma cores (NeoPlasma R4b, R13): they go off
// together with the tank, blasts from outside do not reach them, and a beaten enemy gives them up one by one.

#pragma once

#include "CoreMinimal.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "NeoPlasma/NeoPlasmaBattery.h"
#include "EnemyTankComponent.generated.h"

class AEnemyCharacter;
class ANeoPlasmaCore;
struct FShotDamage;

DECLARE_MULTICAST_DELEGATE_OneParam(FEnemyTankDamagedNative, float /*Damage*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyTankExplodedDynamic, bool, bInstant);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyTankCoresDynamic, int32, CoresLeft);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyTankComponent : public UEnemyBodyPartComponent
{
	GENERATED_BODY()

public:
	UEnemyTankComponent();

	/** The tank's own health, a share of the enemy's full health: it grows with the enemy's level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank", meta = (ClampMin = "0", ClampMax = "1"))
	float HealthShare = 0.f;

	/** What the enemy loses when it explodes, a share of its full health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank", meta = (ClampMin = "0", ClampMax = "1"))
	float OwnerLossShare = 0.f;

	/** What is inside (NeoPlasma R4b). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Battery, Category = "Tank|NeoPlasma")
	FNeoPlasmaBattery Battery;

	/** Once the enemy is beaten, a player this close to the tank (and an arm's length) takes the cores out and puts them in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank|NeoPlasma", meta = (ClampMin = "0", Units = "cm"))
	float TakeRadius = 0.f;

	/** Where it lies once the beaten enemy's fall is over, from where that stood, in its own axes, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tank")
	FVector2D LiesAt = FVector2D::ZeroVector;

	/** Every machine, of the beaten: a wall or an edge is where the tank would lie, so it has to go this much aside while it falls, cm.
	 *  There are always TakeRadius cm around it. */
	UFUNCTION(BlueprintPure, Category = "Tank")
	FVector GetFallShift() const { return FallShift; }

	/** Everything on the tank's bone goes this Share (0-1) of its own way aside, whatever the body does. */
	UFUNCTION(BlueprintCallable, Category = "Tank")
	void SlideAside(float Share);

	/** Every machine: it exploded. bInstant: before the enemy appeared here, show only what is left. */
	UPROPERTY(BlueprintAssignable, Category = "Tank")
	FEnemyTankExplodedDynamic OnExploded;

	/** Every machine: so many cores are left in it (one was taken out or put in, or all are gone with the blast). */
	UPROPERTY(BlueprintAssignable, Category = "Tank")
	FEnemyTankCoresDynamic OnCoresChanged;

	/** Server: a shot took this much of the tank. */
	FEnemyTankDamagedNative& GetDamagedDelegate() { return DamagedDelegate; }

	UFUNCTION(BlueprintPure, Category = "Tank")
	bool HasExploded() const { return Battery.HasExploded(); }

	UFUNCTION(BlueprintPure, Category = "Tank")
	int32 GetCoresLeft() const { return Battery.GetCoresLeft(); }

	/** The whole tank of the beaten Enemy nearest to User, the one that E means; null while the enemy lives. */
	static UEnemyTankComponent* FindForUser(const AEnemyCharacter& Enemy, const AActor& User);

	/** Server: a core comes out of it, loose where the tank is. Null: it is empty. */
	ANeoPlasmaCore* TakeCore();

	/** Server: Core goes into it if it accepts it. */
	void PutCore(AActor& Core);

	/** The tank with cores in it still takes shots; a whole one gives the cores up and takes them in. */
	virtual void HandleOwnerDied() override;

	/** Server: what is left of its health. */
	float GetHealthLeft() const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

#if WITH_EDITOR
	/** It has health, and its explosion does something. */
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;

private:
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);
	void Explode();
	void ShowExploded(bool bInstant);

	UFUNCTION()
	void OnRep_Battery();

	/** Server: a core went in or out. */
	void Changed();
	void ApplyCores();
	/** Shots find it while there is something in it. */
	void ApplyCollision();

	float GetDamageScale() const;

	UPROPERTY(Replicated)
	FVector_NetQuantize10 FallShift = FVector::ZeroVector;

	FEnemyTankDamagedNative DamagedDelegate;
	float DamageTaken = 0.f;

	/** Reach of the interaction, on a whole tank of the beaten. */
	UPROPERTY(Transient)
	TObjectPtr<class USphereComponent> Reach;
};
