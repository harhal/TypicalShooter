// Builds small enemy behaviour trees in memory (the AI component schema of the enemies' assets) and runs an enemy with them.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/StateTreeAIComponentSchema.h"
#include "StateTree.h"
#include "StateTreeCompilerLog.h"
#include "StateTreeEditingSubsystem.h"
#include "StateTreeEditorData.h"
#include "StateTreeFactory.h"
#include "StateTreeState.h"

namespace EnemyTreeTest
{
	/** A tree with nothing but its root state. */
	inline UStateTree* NewTree()
	{
		UStateTreeFactory* Factory = NewObject<UStateTreeFactory>();
		Factory->SetSchemaClass(UStateTreeAIComponentSchema::StaticClass());
		return CastChecked<UStateTree>(Factory->FactoryCreateNew(UStateTree::StaticClass(), GetTransientPackage(), NAME_None, RF_Transient, nullptr, GWarn));
	}

	inline UStateTreeState& RootOf(UStateTree& Tree)
	{
		return *CastChecked<UStateTreeEditorData>(Tree.EditorData)->SubTrees[0];
	}

	inline bool Compile(UStateTree& Tree)
	{
		FStateTreeCompilerLog Log;
		const bool bCompiled = UStateTreeEditingSubsystem::CompileStateTree(&Tree, Log);
		Log.DumpToLog(LogTemp);
		return bCompiled && Tree.IsReadyToRun();
	}

	/** Every tick, go to To if the added condition says so. */
	template <typename TCondition>
	typename TCondition::FInstanceDataType& AddTickTransition(UStateTreeState& From, const UStateTreeState& To)
	{
		FStateTreeTransition& Transition = From.AddTransition(EStateTreeTransitionTrigger::OnTick, EStateTreeTransitionType::GotoState, &To);
		return Transition.AddConditionWithOuter<TCondition>(&From).GetInstanceData();
	}
}

#endif
