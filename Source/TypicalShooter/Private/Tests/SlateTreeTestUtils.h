// Test helpers: find widgets of a Slate type in a built widget tree (depth first).

#pragma once

#include "CoreMinimal.h"
#include "Layout/Children.h"
#include "Widgets/SWidget.h"

namespace SlateTreeTestUtils
{
	inline void CollectOfType(const TSharedRef<SWidget>& Root, const FName Type, TArray<TSharedRef<SWidget>>& Out)
	{
		if (Root->GetType() == Type)
		{
			Out.Add(Root);
		}
		FChildren* Children = Root->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			CollectOfType(Children->GetChildAt(Index), Type, Out);
		}
	}

	template <typename T>
	TSharedPtr<T> FindFirst(const TSharedRef<SWidget>& Root, const FName Type)
	{
		TArray<TSharedRef<SWidget>> Found;
		CollectOfType(Root, Type, Found);
		return Found.Num() > 0 ? StaticCastSharedRef<T>(Found[0]) : TSharedPtr<T>();
	}
}
