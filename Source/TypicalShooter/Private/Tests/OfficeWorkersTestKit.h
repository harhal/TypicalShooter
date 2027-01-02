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
		EOfficeWorkerSlot::Glasses, EOfficeWorkerSlot::Accessory, EOfficeWorkerSlot::NeckImplant, EOfficeWorkerSlot::HeadImplant,
		EOfficeWorkerSlot::EyeImplant, EOfficeWorkerSlot::JawImplant, EOfficeWorkerSlot::ArmImplant,
		EOfficeWorkerSlot::LegImplant};

	/** The places of the implants only some have. */
	inline const TArray<EOfficeWorkerSlot> ExtraImplantSlots = {EOfficeWorkerSlot::HeadImplant, EOfficeWorkerSlot::EyeImplant,
		EOfficeWorkerSlot::JawImplant, EOfficeWorkerSlot::ArmImplant, EOfficeWorkerSlot::LegImplant};

	inline TSoftObjectPtr<USkeletalMesh> AnyMesh(FName Name)
	{
		return TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(FString::Printf(TEXT("/Game/OfficeWorkersTest/%s.%s"), *Name.ToString(), *Name.ToString())));
	}

	inline FOfficeWorkerBody Body(FName Name, EOfficeWorkerGroup Group, FName Complexion)
	{
		FOfficeWorkerBody Part;
		Part.Name = Name;
		Part.Mesh = AnyMesh(Name);
		Part.Group = Group;
		Part.Complexion = Complexion;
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
		Kit->Bodies = {Body(TEXT("Man"), EOfficeWorkerGroup::Male, TEXT("Light")), Body(TEXT("BaldMan"), EOfficeWorkerGroup::Male, TEXT("Dark")),
			Body(TEXT("Woman"), EOfficeWorkerGroup::Female, TEXT("Light")), Body(TEXT("Anybody"), EOfficeWorkerGroup::Universal, TEXT("Dark"))};
		Kit->Hair = {Wearable(TEXT("MaleHair"), MaleOnes), Wearable(TEXT("FemaleBun"), FemaleOnes), Wearable(TEXT("CommonHair"), Everybody),
			Wearable(TEXT("BaldRing"), Mask(EOfficeWorkerGroup::Male), {TEXT("BaldMan")}), Wearable(TEXT("CoilyHair"), Everybody)};
		Kit->Hair.Last().OnlyComplexions = {TEXT("Dark")};
		Kit->Beards = {Wearable(TEXT("ShortBeard"), MaleOnes), Wearable(TEXT("LongBeard"), MaleOnes)};
		Kit->Glasses = {Wearable(TEXT("RoundGlasses"), Everybody), Wearable(TEXT("SquareGlasses"), Everybody)};
		Kit->Accessories = {Wearable(TEXT("Hat"), Everybody), Wearable(TEXT("Headphones"), Everybody)};
		Kit->NeckImplants = {Wearable(TEXT("Neck"), Everybody)};
		Kit->HeadImplants = {Wearable(TEXT("Temple"), Everybody), Wearable(TEXT("Skull"), Everybody)};
		Kit->EyeImplants = {Wearable(TEXT("BlackEye"), Everybody)};
		Kit->JawImplants = {Wearable(TEXT("Jaw"), Everybody)};
		Kit->ArmImplants = {Wearable(TEXT("Hand"), Everybody), Wearable(TEXT("Forearm"), Everybody, {TEXT("Woman"), TEXT("Anybody")})};
		Kit->LegImplants = {Wearable(TEXT("Shin"), Everybody)};
		const auto Forbid = [Kit](FName First, FName Second)
		{
			FOfficeWorkerForbiddenPair& Pair = Kit->ForbiddenPairs.AddDefaulted_GetRef();
			Pair.First = First;
			Pair.Second = Second;
		};
		Forbid(TEXT("Hat"), TEXT("FemaleBun"));
		Forbid(TEXT("Hat"), TEXT("Temple"));
		Forbid(TEXT("Skull"), TEXT("CommonHair"));
		Forbid(TEXT("Jaw"), TEXT("LongBeard"));
		Kit->NoBeardChance = 0.5f;
		Kit->NoGlassesChance = 0.5f;
		Kit->NoAccessoryChance = 0.5f;
		Kit->NoImplantChance = 0.5f;
		Kit->SecondImplantChance = 0.2f;
		Kit->Complexions.SetNum(2);
		Kit->Complexions[0] = {TEXT("Light"), {FLinearColor::White, FLinearColor::Gray, FLinearColor::Red}, {FLinearColor::Black, FLinearColor::Yellow}};
		Kit->Complexions[1] = {TEXT("Dark"), {FLinearColor::Black, FLinearColor::Blue}, {FLinearColor::Black}};
		Kit->Clothes.SetNum(2);
		Kit->ColorParameters = {TEXT("Hair"), TEXT("Skin"), TEXT("Shirt"), TEXT("Trousers"), TEXT("SecondLayer")};
		Kit->Neck = {TEXT("Port"), TEXT("Glow"), 1.f};
		return Kit;
	}
}

#endif
