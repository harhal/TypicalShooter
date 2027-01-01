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
