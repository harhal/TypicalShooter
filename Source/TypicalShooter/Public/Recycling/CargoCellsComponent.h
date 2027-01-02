// Shows its owner's cargo in the cells of a tank (ServiceRobots R18): each cell is a mesh component of the owner and holds one unit.

#pragma once

#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CargoCellsComponent.generated.h"

class UStaticMesh;

UCLASS(ClassGroup = (Recycling), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UCargoCellsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCargoCellsComponent();

	/** Names of the owner's static mesh components, in the order the tank fills. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cargo")
	TArray<FName> Cells;

	/** What a unit of a kind looks like. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cargo", meta = (Categories = "Cargo"))
	TMap<FGameplayTag, TObjectPtr<UStaticMesh>> Meshes;

protected:
	virtual void BeginPlay() override;

private:
	void Show() const;
};
