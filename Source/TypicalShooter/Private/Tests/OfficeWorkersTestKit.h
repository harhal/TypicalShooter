// A small made up kit for the tests of office workers: two male bodies, one female, one universal.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/SkeletalMesh.h"
#include "OfficeWorkers/OfficeWorkerKit.h"

namespace OfficeWorkersTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	constexpr int32 Mask(EOfficeWorkerGroup Group) { return 1 << static_cast<int32>(Group); }
	constexpr int32 MaleOnes = Mask(EOfficeWorkerGroup::Male) | Mask(EOfficeWorkerGroup::Universal);
	constexpr int32 FemaleOnes = Mask(EOfficeWorkerGroup::Female) | Mask(EOfficeWorkerGroup::Universal);
	constexpr int32 Everybody = MaleOnes | FemaleOnes;

	inline const TArray<EOfficeWorkerSlot> Slots = {EOfficeWorkerSlot::Body, EOfficeWorkerSlot::Hair, EOfficeWorkerSlot::Beard,
		EOfficeWorkerSlot::Glasses, EOfficeWorkerSlot::Accessory};

	inline TSoftObjectPtr<USkeletalMesh> AnyMesh(FName Name)
	{
		return TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/OfficeWorkersTest/%s.%s"), *Name.ToString(), *Name.ToString())));
	}

	inline FOfficeWorkerBody Body(FName Name, EOfficeWorkerGroup Group)
	{
		FOfficeWorkerBody Part;
		Part.Name = Name;
		Part.Mesh = AnyMesh(Name);
		Part.Group = Group;
		return Part;
	}

	inline FOfficeWorkerWearable Wearable(FName Name, int32 Groups, const TArray<FName>& OnlyBodies = {})
	{
		FOfficeWorkerWearable Part;
		Part.Name = Name;
		Part.Mesh = AnyMesh(Name);
		Part.BodyGroups = Groups;
		Part.OnlyBodies = OnlyBodies;
		return Part;
	}

	inline UOfficeWorkerKit* MakeKit()
	{
		UOfficeWorkerKit* Kit = NewObject<UOfficeWorkerKit>();
		Kit->Bodies = {Body(TEXT("Man"), EOfficeWorkerGroup::Male), Body(TEXT("BaldMan"), EOfficeWorkerGroup::Male),
			Body(TEXT("Woman"), EOfficeWorkerGroup::Female), Body(TEXT("Anybody"), EOfficeWorkerGroup::Universal)};
		Kit->Hair = {Wearable(TEXT("MaleHair"), MaleOnes), Wearable(TEXT("FemaleBun"), FemaleOnes), Wearable(TEXT("CommonHair"), Everybody),
			Wearable(TEXT("BaldRing"), Mask(EOfficeWorkerGroup::Male), {TEXT("BaldMan")})};
		Kit->Beards = {Wearable(TEXT("ShortBeard"), MaleOnes), Wearable(TEXT("LongBeard"), MaleOnes)};
		Kit->Glasses = {Wearable(TEXT("RoundGlasses"), Everybody), Wearable(TEXT("SquareGlasses"), Everybody)};
		Kit->Accessories = {Wearable(TEXT("Hat"), Everybody), Wearable(TEXT("Headphones"), Everybody)};
		Kit->ForbiddenPairs.AddDefaulted_GetRef().First = TEXT("Hat");
		Kit->ForbiddenPairs.Last().Second = TEXT("FemaleBun");
		Kit->NoBeardChance = 0.5f;
		Kit->NoGlassesChance = 0.5f;
		Kit->NoAccessoryChance = 0.5f;
		Kit->HairColors = {FLinearColor::Black, FLinearColor::Gray};
		Kit->SkinTones = {FLinearColor::White, FLinearColor::Gray, FLinearColor::Black};
		Kit->Clothes.SetNum(2);
		Kit->ColorParameters = {TEXT("Hair"), TEXT("Skin"), TEXT("Shirt"), TEXT("Trousers"), TEXT("SecondLayer")};
		return Kit;
	}
}

#endif
