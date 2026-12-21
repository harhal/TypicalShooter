#include "PowerGrid/ApplyPowerSourcesContentCommandlet.h"

#include "TypicalShooter.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "ItemFragment.h"
#include "ItemsContainer.h"
#include "Loot/LootItemTemplate.h"
#include "Loot/LootTable.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PowerGrid/DefaultLoadout.h"
#include "PowerGrid/PowerSourceItems.h"
#include "StructUtils/InstancedStruct.h"
#include "UI/Style/HudAssetPackages.h"
#include "UI/Style/ItemIcons.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"

namespace ApplyPowerSourcesContent
{
	constexpr const TCHAR* CharacterPath = TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C");
	constexpr const TCHAR* ParticleCorePath = TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_ParticleCore.DA_Loot_ParticleCore");
	constexpr const TCHAR* TablePath = TEXT("/Game/Items/LootTables/Common/Common/Common/DA_LootTable_TestCrate.DA_LootTable_TestCrate");

	bool ApplyStartingItems()
	{
		UClass* Character = LoadClass<UObject>(nullptr, CharacterPath);
		TArray<FStartingInventoryItem>* Items = Character ? ItemIcons::GetStartingItems(*Character->GetDefaultObject()) : nullptr;
		if (!Items)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyPowerSourcesContent: no StartingItems on %s"), CharacterPath);
			return false;
		}
		*Items = DefaultLoadout::MakeStartingItems();
		return HudAssetPackages::Save(*Character->ClassGeneratedBy);
	}

	FString NameOf(const FInstancedStruct& Entry)
	{
		const FInventoryItemManifest* Manifest = Entry.GetPtr<FInventoryItemManifest>();
		const FInfo_ItemFragment* Info = Manifest ? Manifest->GetFragmentOfType<FInfo_ItemFragment>() : nullptr;
		return Info ? Info->DisplayName.ToString() : FString();
	}

	bool Has(const TArray<FInstancedStruct>& Manifests, const TCHAR* Name)
	{
		return Manifests.ContainsByPredicate([Name](const FInstancedStruct& Entry) { return NameOf(Entry) == Name; });
	}

	void Add(TArray<FInstancedStruct>& Manifests, const FInventoryItemManifest& Manifest, const int32 Count = 1)
	{
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Manifests.Add(FInstancedStruct::Make(Manifest));
		}
	}

	/** The particle core's container: energy converter + batteries; any other: soul converter + souls (R17). */
	bool ApplyContainer(TArray<FInstancedStruct>& Manifests)
	{
		if (Has(Manifests, TEXT("Particle Core")))
		{
			Manifests.RemoveAll([](const FInstancedStruct& Entry) { return NameOf(Entry) == TEXT("Particle Core"); });
			Add(Manifests, PowerSourceItems::MakeEnergyConverter());
			Add(Manifests, PowerSourceItems::MakeBattery(), 3);
			return true;
		}
		if (!Has(Manifests, TEXT("Energy Converter")) && !Has(Manifests, TEXT("Soul Converter")))
		{
			Add(Manifests, PowerSourceItems::MakeSoulConverter());
			Add(Manifests, PowerSourceItems::MakeSoul(), 2);
			return true;
		}
		return false;
	}

	bool ApplyLevelContainers()
	{
		const UWorld* Level = LoadObject<UWorld>(nullptr, ItemIcons::LevelPath);
		if (!Level || !Level->PersistentLevel)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyPowerSourcesContent: cannot load %s"), ItemIcons::LevelPath);
			return false;
		}
		// A commandlet loads the level without its external actors: load their packages explicitly.
		const FString ExternalDir = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("__ExternalActors__"),
			FPaths::GetPath(FString(ItemIcons::LevelPath)).RightChop(6), FPackageName::GetShortName(Level->GetPackage()));
		TArray<FString> Files;
		IFileManager::Get().FindFilesRecursive(Files, *ExternalDir, TEXT("*.uasset"), true, false);
		// Collected first: making the items loads their icons, which must not happen while iterating a package.
		TArray<TPair<AItemsContainer*, UPackage*>> Containers;
		for (const FString& File : Files)
		{
			FString PackageName;
			if (!FPackageName::TryConvertFilenameToLongPackageName(File, PackageName))
			{
				continue;
			}
			UPackage* Package = LoadPackage(nullptr, *PackageName, LOAD_None);
			ForEachObjectWithPackage(Package, [&Containers, Package](UObject* Object)
			{
				AItemsContainer* Container = Cast<AItemsContainer>(Object);
				if (Container && !Container->HasAnyFlags(RF_ClassDefaultObject))
				{
					Containers.Add({ Container, Package });
				}
				return true;
			});
		}
		bool bOk = true;
		for (const TPair<AItemsContainer*, UPackage*>& Container : Containers)
		{
			if (ApplyContainer(Container.Key->ItemsManifest))
			{
				bOk &= HudAssetPackages::SavePackage(*Container.Value);
			}
		}
		return bOk;
	}

	struct FConverterTemplate
	{
		const TCHAR* Name;
		EPowerSourceRefill Refill;
		int32 Power;
		int32 MinCapacity;
		int32 MaxCapacity;
		float RefillTime;
		float Weight;
	};

	constexpr FConverterTemplate Converters[] = {
		{ TEXT("Pain Converter"), EPowerSourceRefill::Pain, 1, 3, 5, 1.5f, 1.f },
		{ TEXT("Energy Converter"), EPowerSourceRefill::Battery, 2, 5, 8, 2.f, 1.f },
		{ TEXT("Soul Converter"), EPowerSourceRefill::Soul, 3, 8, 12, 1.f, 0.3f },
	};

	FString PackageOf(const FConverterTemplate& Converter)
	{
		return FString::Printf(TEXT("/Game/Items/LootTemplates/Common/Common/Common/DA_Loot_%s"), *FString(Converter.Name).Replace(TEXT(" "), TEXT("")));
	}

	ULootItemTemplate* MakeTemplate(const ULootItemTemplate& Base, const FConverterTemplate& Converter)
	{
		const FString PackagePath = PackageOf(Converter);
		UPackage* Package = CreatePackage(*PackagePath);
		ULootItemTemplate* Template = DuplicateObject<ULootItemTemplate>(&Base, Package, *FPackageName::GetLongPackageAssetName(PackagePath));
		Template->SetFlags(RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(Template);
		Template->Source.Power = FLootIntRange(Converter.Power, Converter.Power, true);
		Template->Source.Capacity = FLootIntRange(Converter.MinCapacity, Converter.MaxCapacity, true);
		Template->Source.Refill = Converter.Refill;
		Template->Source.RefillTime = FLootFloatRange(Converter.RefillTime, Converter.RefillTime);
		Template->Source.HealthCostPercent = FLootFloatRange(4.f, 6.f);
		Template->Source.ItemsPerRefill = FLootIntRange(1, 1);
		Template->DisplayName = FText::FromString(Converter.Name);
		Template->DescriptionFormat = FText::FromString(TEXT("Power source: {Power} power, {Capacity} charges, refills in {RefillTime} s."));
		UTexture2D* Icon = ItemIcons::Find(ItemIcons::ForName(Converter.Name));
		Template->DefaultIcon = Icon;
		for (TPair<TObjectPtr<const ULootRarity>, TObjectPtr<UTexture2D>>& Pair : Template->IconsByRarity)
		{
			Pair.Value = Icon;
		}
		return Template;
	}

	bool ApplyLoot()
	{
		const ULootItemTemplate* Base = LoadObject<ULootItemTemplate>(nullptr, ParticleCorePath, nullptr, LOAD_NoWarn | LOAD_Quiet);
		ULootTable* Table = LoadObject<ULootTable>(nullptr, TablePath);
		if (!Base || !Table)
		{
			UE_LOG(LogTypicalShooter, Display, TEXT("ApplyPowerSourcesContent: no particle core template / table, loot already done"));
			return true;
		}
		const FLootTemplateEntry* BaseEntry = Table->Templates.FindByPredicate([Base](const FLootTemplateEntry& Entry) { return Entry.Template == Base; });
		const float BaseWeight = BaseEntry ? BaseEntry->Weight : 1.f;
		Table->Templates.RemoveAll([Base](const FLootTemplateEntry& Entry) { return Entry.Template == Base; });
		bool bOk = true;
		for (const FConverterTemplate& Converter : Converters)
		{
			ULootItemTemplate* Template = MakeTemplate(*Base, Converter);
			bOk &= HudAssetPackages::Save(*Template);
			FLootTemplateEntry Entry;
			Entry.Template = Template;
			Entry.Weight = BaseWeight * Converter.Weight;
			Table->Templates.Add(Entry);
		}
		return bOk && HudAssetPackages::Save(*Table);
	}
}
#endif

int32 UApplyPowerSourcesContentCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace ApplyPowerSourcesContent;
	bool bOk = ApplyStartingItems();
	bOk &= ApplyLevelContainers();
	bOk &= ApplyLoot();
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyPowerSourcesContent: %s"), bOk ? TEXT("done") : TEXT("FAILED"));
	return bOk ? 0 : 1;
#else
	return 1;
#endif
}
