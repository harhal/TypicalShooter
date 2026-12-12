// Reading the trigger slots of a tile prefab from its class, without spawning it (PuzzleSlots R2).

#include "LevelGen/Tiles/LevelTriggerSlots.h"

#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"

namespace LevelTriggerSlotsPrivate
{
	/** A native component's transform in the actor's frame (the root's relative transform is the spawn transform). */
	FTransform GetNativeTransform(const USceneComponent& Component)
	{
		FTransform Result = FTransform::Identity;
		for (const USceneComponent* Part = &Component; Part && Part->GetAttachParent(); Part = Part->GetAttachParent())
		{
			Result = Result * Part->GetRelativeTransform();
		}
		return Result;
	}

	void AddIfSlot(const UActorComponent* Component, const FTransform& Transform, TArray<FLevelTileTriggerSlot>& Out)
	{
		if (const ULevelTriggerSlotComponent* Slot = Cast<ULevelTriggerSlotComponent>(Component))
		{
			Out.Add({Transform, Slot->Kinds});
		}
	}

	struct FWalker
	{
		const AActor* Defaults = nullptr;
		UBlueprintGeneratedClass* Actual = nullptr;
		/** Transforms of the blueprint components met so far, by variable name. */
		TMap<FName, FTransform> Known;
		/** Where root nodes attach: the native root, else the first blueprint root. */
		TOptional<FTransform> RootFrame;
		TArray<FLevelTileTriggerSlot> Slots;

		FTransform FindParent(const USCS_Node& Node)
		{
			if (Node.ParentComponentOrVariableName != NAME_None)
			{
				if (Node.bIsParentComponentNative)
				{
					for (const UActorComponent* Component : Defaults->GetComponents())
					{
						const USceneComponent* Scene = Cast<USceneComponent>(Component);
						if (Scene && Scene->GetFName() == Node.ParentComponentOrVariableName)
						{
							return GetNativeTransform(*Scene);
						}
					}
				}
				else if (const FTransform* Parent = Known.Find(Node.ParentComponentOrVariableName))
				{
					return *Parent;
				}
			}
			return RootFrame.Get(FTransform::Identity);
		}

		void Visit(const USCS_Node& Node, const FTransform& Parent, const bool bRootNode)
		{
			const UActorComponent* Template = Node.GetActualComponentTemplate(Actual);
			const USceneComponent* Scene = Cast<USceneComponent>(Template);
			// The first root of an actor without a native root becomes the root: its own transform is the spawn's.
			const bool bBecomesRoot = bRootNode && !RootFrame.IsSet() && Scene;
			const FTransform Transform = bBecomesRoot ? FTransform::Identity : (Scene ? Scene->GetRelativeTransform() * Parent : Parent);
			if (bBecomesRoot)
			{
				RootFrame = Transform;
			}
			Known.Add(Node.GetVariableName(), Transform);
			AddIfSlot(Template, Transform, Slots);
			for (const USCS_Node* Child : Node.GetChildNodes())
			{
				if (Child)
				{
					Visit(*Child, Transform, false);
				}
			}
		}
	};
}

TArray<FLevelTileTriggerSlot> LevelTriggerSlots::Collect(const UClass* Prefab)
{
	using namespace LevelTriggerSlotsPrivate;
	if (!Prefab || !Prefab->IsChildOf<AActor>())
	{
		return {};
	}
	FWalker Walker;
	Walker.Defaults = Prefab->GetDefaultObject<AActor>();
	Walker.Actual = const_cast<UBlueprintGeneratedClass*>(Cast<UBlueprintGeneratedClass>(Prefab));
	for (const UActorComponent* Component : Walker.Defaults->GetComponents())
	{
		if (const USceneComponent* Scene = Cast<USceneComponent>(Component))
		{
			AddIfSlot(Scene, GetNativeTransform(*Scene), Walker.Slots);
		}
	}
	if (Walker.Defaults->GetRootComponent())
	{
		Walker.RootFrame = FTransform::Identity;
	}
	TArray<const UBlueprintGeneratedClass*> Chain;
	UBlueprintGeneratedClass::GetGeneratedClassesHierarchy(Prefab, Chain);
	// Base classes first: their components are the parents of the derived ones.
	for (int32 Index = Chain.Num() - 1; Index >= 0; --Index)
	{
		if (const USimpleConstructionScript* Script = Chain[Index]->SimpleConstructionScript)
		{
			for (const USCS_Node* Node : Script->GetRootNodes())
			{
				if (Node)
				{
					Walker.Visit(*Node, Walker.FindParent(*Node), true);
				}
			}
		}
	}
	return Walker.Slots;
}
