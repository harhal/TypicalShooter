// Remembers what a materialization circle told its blueprint; a component whose actor may not vanish; an actor that every machine sees
// and that remembers what it was told there.

#pragma once

#include "GameFramework/Actor.h"
#include "Materialization/MaterializationComponent.h"
#include "TestMaterializationListener.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestMaterializationListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleStarted(const EMaterializationPass Pass, const float Elapsed) { Started.Add(Pass); LastElapsed = Elapsed; }

	UFUNCTION()
	void HandleDone(const EMaterializationPass Pass) { Done.Add(Pass); }

	void Listen(UMaterializationComponent& Circle)
	{
		Circle.OnStarted.AddUniqueDynamic(this, &UTestMaterializationListener::HandleStarted);
		Circle.OnDone.AddUniqueDynamic(this, &UTestMaterializationListener::HandleDone);
	}

	TArray<EMaterializationPass> Started;
	TArray<EMaterializationPass> Done;
	float LastElapsed = 0.f;
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestStayingMaterialization : public UMaterializationComponent
{
	GENERATED_BODY()

protected:
	virtual bool CanVanish() const override { return false; }
};

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API ATestMaterializingActor : public AActor
{
	GENERATED_BODY()

public:
	ATestMaterializingActor()
	{
		bReplicates = true;
		bAlwaysRelevant = true;
		Circle = CreateDefaultSubobject<UMaterializationComponent>(TEXT("Circle"));
	}

	virtual void PostInitializeComponents() override
	{
		Super::PostInitializeComponents();
		Heard = NewObject<UTestMaterializationListener>(this);
		Heard->Listen(*Circle);
	}

	UPROPERTY()
	TObjectPtr<UMaterializationComponent> Circle;

	UPROPERTY()
	TObjectPtr<UTestMaterializationListener> Heard;
};
