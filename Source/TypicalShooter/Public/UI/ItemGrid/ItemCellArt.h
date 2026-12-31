// The pictures of item cells, loaded once and kept while somebody draws them: the frame, the hexagon, the arrow of a port, the icons of roles and kinds of items.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"

class UTexture2D;

class TYPICALSHOOTER_API FItemCellArt
{
public:
	/** Shared by all the widgets that hold it. */
	static TSharedRef<const FItemCellArt> Get();

	FItemCellArt();

	FSlateBrush Frame;
	FSlateBrush Plate;
	FSlateBrush Arrow;

	struct FTagArt
	{
		FSlateBrush Icon;
		FLinearColor Color = FLinearColor::White;
	};
	/** Of a role or a kind of items; null if the project settings don't describe it. */
	const FTagArt* Find(const FGameplayTag& Takes) const { return Tags.Find(Takes); }

private:
	FSlateBrush Load(const TSoftObjectPtr<UTexture2D>& Texture);

	TMap<FGameplayTag, FTagArt> Tags;
	TArray<TStrongObjectPtr<UTexture2D>> Textures;
};
