// States and effort of a prefab read from its class (TileStates R11, R12): a blueprint component, none, an override.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/InheritableComponentHandler.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/States/TileStateInfo.h"
#include "TileStatesTestActors.h"
#include "UObject/Package.h"

namespace TileStatesCollectTest
{
	UBlueprint* MakeBlueprint(UClass* Parent, const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/TileStatesCollectTest/%s"), Name));
		return FKismetEditorUtilities::CreateBlueprint(Parent, Package, Name, BPTYPE_Normal, UBlueprint::StaticClass(),
			UBlueprintGeneratedClass::StaticClass());
	}

	void Release(UBlueprint* Blueprint)
	{
		Blueprint->ClearFlags(RF_Public | RF_Standalone);
		Blueprint->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesCollectTest, "TypicalShooter.TileStates.Collect",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesCollectTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesCollectTest;
	UBlueprint* Base = MakeBlueprint(AActor::StaticClass(), TEXT("BP_StateBase"));
	USCS_Node* Node = Base->SimpleConstructionScript->CreateNode(ULevelStateComponent::StaticClass(), TEXT("State"));
	ULevelStateComponent* Template = CastChecked<ULevelStateComponent>(Node->ComponentTemplate);
	Template->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
	Template->Effort = 3;
	Base->SimpleConstructionScript->AddNode(Node);
	FKismetEditorUtilities::CompileBlueprint(Base);

	const FTileStateInfo Info = TileStates::Describe(Base->GeneratedClass);
	TestTrue(TEXT("Has a state"), Info.bHasState);
	TestTrue(TEXT("Awaits power"), Info.Supports(ETileState::AwaitingPower));
	TestTrue(TEXT("Ready always"), Info.Supports(ETileState::Ready));
	TestFalse(TEXT("Not sealed"), Info.Supports(ETileState::Sealed));
	TestEqual(TEXT("Effort"), Info.Effort, 3);

	UBlueprint* Derived = MakeBlueprint(Base->GeneratedClass, TEXT("BP_StateDerived"));
	UInheritableComponentHandler* Overrides = Derived->GetInheritableComponentHandler(true);
	ULevelStateComponent* Override = CastChecked<ULevelStateComponent>(Overrides->CreateOverridenComponentTemplate(FComponentKey(Node)));
	Override->Effort = 1;
	FKismetEditorUtilities::CompileBlueprint(Derived);
	const FTileStateInfo Own = TileStates::Describe(Derived->GeneratedClass);
	TestEqual(TEXT("A derived prefab's own effort"), Own.Effort, 1);
	TestTrue(TEXT("with the inherited states"), Own.Supports(ETileState::AwaitingPower));

	const FTileStateInfo Native = TileStates::Describe(ATileStatesTestObject::StaticClass());
	TestTrue(TEXT("A native component is read too"), Native.Supports(ETileState::Sealed) && !Native.Supports(ETileState::Broken));
	TestEqual(TEXT("with its effort"), Native.Effort, 2);

	TestFalse(TEXT("A prefab without the component has no state"), TileStates::Describe(AActor::StaticClass()).bHasState);
	TestFalse(TEXT("No prefab"), TileStates::Describe(nullptr).Supports(ETileState::Ready));
	Release(Derived);
	Release(Base);
	return true;
}

#endif
