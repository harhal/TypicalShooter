// Combat HUD, map of the inventory grid (MVP): keeps an IGridMap_View in sync with an IGridMap_Model - pushes the map when the model or
// the view is set and on every change of the model.

#pragma once

#include "CoreMinimal.h"
#include "UI/CombatHud/GridMap_Model.h"
#include "UObject/Object.h"
#include "UObject/WeakInterfacePtr.h"
#include "GridMap_Presenter.generated.h"

class IGridMap_View;

UCLASS()
class TYPICALSHOOTER_API UGridMap_Presenter : public UObject
{
	GENERATED_BODY()

public:
	/** InModel may be null (no pawn): an empty map. */
	void SetModel(UObject* InModel);
	void SetView(const TSharedPtr<IGridMap_View>& InView);

	virtual void BeginDestroy() override;

private:
	void Unbind();
	void Refresh() const;

	TWeakInterfacePtr<IGridMap_Model> Model;
	TWeakPtr<IGridMap_View> View;
	FDelegateHandle ChangedHandle;
};
