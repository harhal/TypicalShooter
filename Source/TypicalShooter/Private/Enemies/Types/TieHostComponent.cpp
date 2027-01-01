#include "Enemies/Types/TieHostComponent.h"

#include "OfficeWorkers/OfficeWorker.h"

UTieHostComponent& UTieHostComponent::PutOn(AOfficeWorker& Worker)
{
	UTieHostComponent* Component = NewObject<UTieHostComponent>(&Worker);
	Component->RegisterComponent();
	return *Component;
}
