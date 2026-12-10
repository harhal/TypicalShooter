// A telegraphed attack of an enemy type (enemy tactics, block C): a kind of sign (wind-up, channel, mark...) and the time
// until it goes off, started and ended on the server and replicated, so every client shows the sign (R22). The server
// reports the end of a telegraph that ran out (not of a cancelled one): the type then makes its attack. A grey box
// marker above the owner shows a running telegraph, growing towards its end; types add their own signs (beam, circle).

#pragma once

#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "UI/Style/HudStyleSettings.h"
#include "EnemyTelegraphComponent.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EEnemyTelegraphKind : uint8
{
	None,
	/** A crouch before a lunge / dash. */
	WindUp,
	/** A channel towards the target (hacker). */
	Channel,
	/** A mark on the floor (caster). */
	Mark,
	/** A link to an ally (buffer). */
	Link,
	/** A summoning ritual. */
	Ritual,
	/** A fuse before an explosion. */
	Fuse,
};

USTRUCT(BlueprintType)
struct FEnemyTelegraph
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	EEnemyTelegraphKind Kind = EEnemyTelegraphKind::None;

	/** Server world time it started. */
	UPROPERTY()
	double StartTime = 0.0;

	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	float Duration = 0.f;

	/** Where the sign is (a mark's spot); zero when it is on the owner. */
	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	FVector_NetQuantize Location = FVector::ZeroVector;

	/** Who it aims at (the channel's / link's other end), if anyone. */
	UPROPERTY(BlueprintReadOnly, Category = "Telegraph")
	TObjectPtr<AActor> Target;

	/** Bumped on every start, so a restart of the same telegraph replicates as a change. */
	UPROPERTY()
	uint8 Serial = 0;
};

DECLARE_MULTICAST_DELEGATE(FEnemyTelegraphChangedNative);
DECLARE_MULTICAST_DELEGATE_OneParam(FEnemyTelegraphFinishedNative, EEnemyTelegraphKind /*Kind*/);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FEnemyTelegraphChangedDynamic, EEnemyTelegraphKind, Kind);

UCLASS(ClassGroup = (Enemies), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyTelegraphComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEnemyTelegraphComponent();

	/** The grey box marker: above the owner's origin, side in cm at the start (twice that at the end), colour. */
	UPROPERTY(EditAnywhere, Category = "Telegraph|Look")
	FVector MarkerOffset = FVector(0.f, 0.f, 120.f);

	UPROPERTY(EditAnywhere, Category = "Telegraph|Look", meta = (ClampMin = "1"))
	float MarkerSize = 12.f;

	UPROPERTY(EditAnywhere, Category = "Telegraph|Look")
	EHudColor MarkerColor = EHudColor::Danger;

	/** Fires on every machine when a telegraph starts or ends (Kind = None at the end). */
	UPROPERTY(BlueprintAssignable, Category = "Telegraph")
	FEnemyTelegraphChangedDynamic OnTelegraphChanged;

	/** Server: show Kind for Duration seconds (a running one is replaced). */
	void Start(EEnemyTelegraphKind Kind, float Duration, const FVector& Location = FVector::ZeroVector, AActor* Target = nullptr);

	/** Server: end the running telegraph without its attack. */
	void Cancel();

	UFUNCTION(BlueprintPure, Category = "Telegraph")
	bool IsTelegraphing() const { return Telegraph.Kind != EEnemyTelegraphKind::None; }

	UFUNCTION(BlueprintPure, Category = "Telegraph")
	EEnemyTelegraphKind GetKind() const { return Telegraph.Kind; }

	const FEnemyTelegraph& GetTelegraph() const { return Telegraph; }

	/** Seconds left, 0 when none runs. */
	UFUNCTION(BlueprintPure, Category = "Telegraph")
	float GetRemaining() const;

	/** 0 at the start, 1 at the end. */
	UFUNCTION(BlueprintPure, Category = "Telegraph")
	float GetProgress() const;

	UStaticMeshComponent* GetMarker() const { return Marker; }

	/** Every machine: a telegraph started or ended. */
	FEnemyTelegraphChangedNative& GetChangedDelegate() { return ChangedNative; }

	/** Server: a telegraph ran out (its attack goes off now); not after Cancel or a replacing Start. */
	FEnemyTelegraphFinishedNative& GetFinishedDelegate() { return FinishedNative; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UFUNCTION()
	void OnRep_Telegraph();

	/** Server: replace the state and tell everyone. */
	void SetTelegraph(const FEnemyTelegraph& NewTelegraph);
	void HandleChanged();
	double GetServerTime() const;
	void BuildMarker();
	void UpdateMarker() const;

	UPROPERTY(ReplicatedUsing = OnRep_Telegraph)
	FEnemyTelegraph Telegraph;

	FEnemyTelegraphChangedNative ChangedNative;
	FEnemyTelegraphFinishedNative FinishedNative;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Marker;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MarkerMaterial;
};
