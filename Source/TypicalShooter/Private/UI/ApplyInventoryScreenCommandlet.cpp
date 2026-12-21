#include "UI/ApplyInventoryScreenCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR
#include "Blueprint/WidgetTree.h"
#include "Components/PanelWidget.h"
#include "EdGraph/EdGraph.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_Event.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Style/HudAssetPackages.h"
#include "UI/Widget/InventoryScreenWidget.h"
#include "WidgetBlueprint.h"

namespace ApplyInventoryScreen
{
	const FName ScreenName(TEXT("InventoryScreen"));

	FName GetEventName(const UEdGraphNode& Node)
	{
		if (const UK2Node_CustomEvent* Custom = Cast<UK2Node_CustomEvent>(&Node))
		{
			return Custom->CustomFunctionName;
		}
		const UK2Node_Event* Event = Cast<UK2Node_Event>(&Node);
		return Event ? Event->EventReference.GetMemberName() : NAME_None;
	}

	void CollectConnected(UEdGraphNode* Node, TSet<UEdGraphNode*>& Out)
	{
		bool bKnown = false;
		Out.Add(Node, &bKnown);
		if (bKnown)
		{
			return;
		}
		for (const UEdGraphPin* Pin : Node->Pins)
		{
			for (const UEdGraphPin* Other : Pin->LinkedTo)
			{
				CollectConnected(Other->GetOwningNode(), Out);
			}
		}
	}

	/** Removes the events and everything wired to them. */
	int32 RemoveEvents(UBlueprint& Blueprint, const TArray<FName>& Events)
	{
		TSet<UEdGraphNode*> Nodes;
		for (const UEdGraph* Graph : Blueprint.UbergraphPages)
		{
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (Node && Events.Contains(GetEventName(*Node)))
				{
					CollectConnected(Node, Nodes);
				}
			}
		}
		for (UEdGraphNode* Node : Nodes)
		{
			FBlueprintEditorUtils::RemoveNode(&Blueprint, Node, true);
		}
		return Nodes.Num();
	}

	void Discard(UWidgetBlueprint& Blueprint, UWidget& Widget)
	{
		TArray<UWidget*> Widgets;
		UWidgetTree::GetChildWidgets(&Widget, Widgets);
		for (UWidget* Child : Widgets)
		{
			Blueprint.OnVariableRemoved(Child->GetFName());
		}
		Widgets.Add(&Widget);
		for (UWidget* Each : Widgets)
		{
			Each->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors);
		}
	}

	bool ReplaceScreen(UWidgetBlueprint& Blueprint)
	{
		UWidgetTree& Tree = *Blueprint.WidgetTree;
		UWidget* Old = Tree.FindWidget(ScreenName);
		if (!Old || Old->IsA<UInventoryScreenWidget>())
		{
			return Old != nullptr;
		}
		UPanelWidget* Parent = Old->GetParent();
		UInventoryScreenWidget* Screen = Tree.ConstructWidget<UInventoryScreenWidget>();
		if (!Parent || !Parent->ReplaceChild(Old, Screen))
		{
			return false;
		}
		Discard(Blueprint, *Old);
		Screen->Rename(*ScreenName.ToString(), &Tree, REN_DontCreateRedirectors);
		Screen->bIsVariable = true;
		return true;
	}

	bool CompileAndSave(UBlueprint& Blueprint)
	{
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(&Blueprint);
		FKismetEditorUtilities::CompileBlueprint(&Blueprint);
		return Blueprint.Status != BS_Error && HudAssetPackages::Save(Blueprint);
	}
}
#endif

int32 UApplyInventoryScreenCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace ApplyInventoryScreen;
	UBlueprint* Controller = LoadObject<UBlueprint>(nullptr, TEXT("/Game/Framework/Blueprints/Common/Common/Common/BP_FirstPersonPlayerController.BP_FirstPersonPlayerController"));
	UWidgetBlueprint* Hud = LoadObject<UWidgetBlueprint>(nullptr, TEXT("/Game/UI/Widgets/Common/Common/Common/BP_HUD.BP_HUD"));
	if (!Controller || !Hud)
	{
		return 1;
	}
	// The controller first: its nodes refer to the widgets that go away.
	const int32 NumController = RemoveEvents(*Controller, {TEXT("OnInventoryOpened"), TEXT("OnInventoryClosed"),
		TEXT("OnItemsContainerOpened"), TEXT("OnItemsContainerClosed")});
	if (NumController > 0 && !CompileAndSave(*Controller))
	{
		return 1;
	}
	const int32 NumHud = RemoveEvents(*Hud, {TEXT("SetContainer")});
	const bool bHadScreen = Hud->WidgetTree->FindWidget<UInventoryScreenWidget>(ScreenName) != nullptr;
	if (!ReplaceScreen(*Hud) || ((NumHud > 0 || !bHadScreen) && !CompileAndSave(*Hud)))
	{
		return 1;
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyInventoryScreen: removed %d controller nodes, %d HUD nodes, screen %s"),
		NumController, NumHud, bHadScreen ? TEXT("already there") : TEXT("placed"));
	return 0;
#else
	return 1;
#endif
}
