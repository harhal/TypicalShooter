#include "OfficeWorkers/OfficeWorkerLook.h"

namespace OfficeWorkerLookFields
{
	FName FOfficeWorkerLook::* Of(EOfficeWorkerSlot Slot)
	{
		switch (Slot)
		{
		case EOfficeWorkerSlot::Hair: return &FOfficeWorkerLook::Hair;
		case EOfficeWorkerSlot::Beard: return &FOfficeWorkerLook::Beard;
		case EOfficeWorkerSlot::Glasses: return &FOfficeWorkerLook::Glasses;
		case EOfficeWorkerSlot::Accessory: return &FOfficeWorkerLook::Accessory;
		case EOfficeWorkerSlot::NeckImplant: return &FOfficeWorkerLook::NeckImplant;
		case EOfficeWorkerSlot::HeadImplant: return &FOfficeWorkerLook::HeadImplant;
		case EOfficeWorkerSlot::EyeImplant: return &FOfficeWorkerLook::EyeImplant;
		case EOfficeWorkerSlot::JawImplant: return &FOfficeWorkerLook::JawImplant;
		case EOfficeWorkerSlot::ArmImplant: return &FOfficeWorkerLook::ArmImplant;
		case EOfficeWorkerSlot::LegImplant: return &FOfficeWorkerLook::LegImplant;
		default: return &FOfficeWorkerLook::Body;
		}
	}
}

FName FOfficeWorkerLook::GetPart(EOfficeWorkerSlot Slot) const
{
	return this->*OfficeWorkerLookFields::Of(Slot);
}

void FOfficeWorkerLook::SetPart(EOfficeWorkerSlot Slot, FName Part)
{
	this->*OfficeWorkerLookFields::Of(Slot) = Part;
}
