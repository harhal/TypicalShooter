// Tests for network replication of game data: nothing replicated may contain a TMap / TSet that the generic
// (property-by-property) net serialization would meet — it logs "Replicated TMaps are not supported." and drops it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UObject/CoreNet.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/UObjectIterator.h"

namespace ReplicationTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** Walks what the generic net serialization of a property reaches; collects the paths of maps / sets. */
	class FNetMapFinder
	{
	public:
		TArray<FString> Found;

		void WalkProperty(const FProperty* Property, const FString& Path)
		{
			if (Property->HasAnyPropertyFlags(CPF_RepSkip))
			{
				return;
			}
			if (Property->IsA<FMapProperty>() || Property->IsA<FSetProperty>())
			{
				Found.AddUnique(Path);
			}
			else if (const FArrayProperty* Array = CastField<FArrayProperty>(Property))
			{
				WalkProperty(Array->Inner, Path + TEXT("[]"));
			}
			else if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property))
			{
				if (StructProperty->Struct == FInstancedStruct::StaticStruct())
				{
					WalkInstancedStruct(StructProperty, Path);
				}
				else
				{
					WalkStruct(StructProperty->Struct, Path);
				}
			}
		}

		void WalkStruct(const UScriptStruct* Struct, const FString& Path)
		{
			// A native NetSerialize replaces the property-by-property serialization.
			if (Struct->StructFlags & STRUCT_NetSerializeNative)
			{
				return;
			}
			if (Visited.Contains(Struct))
			{
				return;
			}
			Visited.Add(Struct);
			for (TFieldIterator<FProperty> It(Struct); It; ++It)
			{
				WalkProperty(*It, FString::Printf(TEXT("%s.%s"), *Path, *It->GetName()));
			}
		}

	private:
		TSet<const UScriptStruct*> Visited;

		/** An instanced struct is net serialized through its contained struct: walk every struct it may hold. */
		void WalkInstancedStruct(const FStructProperty* Property, const FString& Path)
		{
			const UScriptStruct* Base = nullptr;
#if WITH_METADATA
			const FString BaseName = Property->GetMetaData(TEXT("BaseStruct"));
			if (!BaseName.IsEmpty())
			{
				Base = UClass::TryFindTypeSlow<UScriptStruct>(BaseName);
			}
#endif
			for (TObjectIterator<UScriptStruct> It; It; ++It)
			{
				const bool bGameStruct = It->GetOutermost()->GetName() == TEXT("/Script/TypicalShooter");
				if (Base ? It->IsChildOf(Base) : bGameStruct)
				{
					WalkStruct(*It, FString::Printf(TEXT("%s<%s>"), *Path, *It->GetName()));
				}
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReplicationNoMapsTest, "TypicalShooter.Replication.NoReplicatedMaps", ReplicationTest::Flags)
bool FReplicationNoMapsTest::RunTest(const FString& Parameters)
{
	ReplicationTest::FNetMapFinder Finder;
	int32 ReplicatedProperties = 0;
	for (TObjectIterator<UClass> ClassIt; ClassIt; ++ClassIt)
	{
		const UClass* Class = *ClassIt;
		if (Class->GetOutermost()->GetName() != TEXT("/Script/TypicalShooter"))
		{
			continue;
		}
		for (TFieldIterator<FProperty> It(Class, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_Net))
			{
				++ReplicatedProperties;
				Finder.WalkProperty(*It, FString::Printf(TEXT("%s.%s"), *Class->GetName(), *It->GetName()));
			}
		}
		for (TFieldIterator<UFunction> FuncIt(Class, EFieldIteratorFlags::ExcludeSuper); FuncIt; ++FuncIt)
		{
			if (FuncIt->HasAnyFunctionFlags(FUNC_Net))
			{
				for (TFieldIterator<FProperty> It(*FuncIt); It; ++It)
				{
					Finder.WalkProperty(*It, FString::Printf(TEXT("%s::%s(%s)"), *Class->GetName(), *FuncIt->GetName(), *It->GetName()));
				}
			}
		}
	}

	TestTrue(TEXT("Found the game's replicated properties"), ReplicatedProperties > 0);
	for (const FString& Path : Finder.Found)
	{
		AddError(FString::Printf(TEXT("Replicated map / set without a native NetSerialize: %s"), *Path));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReplicationShotDamageTest, "TypicalShooter.Replication.ShotDamageNetSerialize", ReplicationTest::Flags)
bool FReplicationShotDamageTest::RunTest(const FString& Parameters)
{
	UScriptStruct* Struct = FShotDamage::StaticStruct();
	if (!TestTrue(TEXT("FShotDamage has a native NetSerialize"), (Struct->StructFlags & STRUCT_NetSerializeNative) != 0))
	{
		return false;
	}

	FShotDamage Sent;
	Sent.Amounts.Add(ShootingTags::Damage_Type_Physical, 30.f);
	Sent.Amounts.Add(ShootingTags::Damage_Type_Acid, 12.5f);
	Sent.Tags.AddTag(ShootingTags::Damage_Trait_Piercing);

	// Net archives: the plain bit archives do not serialize FName (gameplay tags).
	FNetBitWriter Writer(nullptr, 8192);
	bool bSaved = false;
	Struct->GetCppStructOps()->NetSerialize(Writer, nullptr, bSaved, &Sent);

	FShotDamage Received;
	Received.Amounts.Add(ShootingTags::Damage_Type_Ice, 99.f);
	FNetBitReader Reader(nullptr, Writer.GetData(), Writer.GetNumBits());
	bool bLoaded = false;
	Struct->GetCppStructOps()->NetSerialize(Reader, nullptr, bLoaded, &Received);

	TestTrue(TEXT("Saved"), bSaved);
	TestTrue(TEXT("Loaded"), bLoaded);
	TestFalse(TEXT("Reader not overflowed"), Reader.IsError());
	TestEqual(TEXT("Same number of types"), Received.Amounts.Num(), 2);
	TestEqual(TEXT("Physical amount"), Received.Get(ShootingTags::Damage_Type_Physical), 30.f);
	TestEqual(TEXT("Acid amount"), Received.Get(ShootingTags::Damage_Type_Acid), 12.5f);
	TestTrue(TEXT("The tags"), Received.Tags == Sent.Tags);
	TestEqual(TEXT("Old types are replaced"), Received.Get(ShootingTags::Damage_Type_Ice), 0.f);
	return true;
}

#endif
