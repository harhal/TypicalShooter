// Puts a picked look on an office worker: meshes on the pose of the body, morphs that make the parts fit each other, colours.

#pragma once

#include "CoreMinimal.h"

class AOfficeWorker;
class UOfficeWorkerKit;
struct FOfficeWorkerLook;

namespace OfficeWorkerDressing
{
	/** Loads the parts of the look at once. */
	TYPICALSHOOTER_API void Dress(const AOfficeWorker& Worker, const UOfficeWorkerKit& Kit, const FOfficeWorkerLook& Look);

	/** The inserts of the neck implant glow or are matt again; for a dressed worker. */
	TYPICALSHOOTER_API void LightNeck(const AOfficeWorker& Worker, const UOfficeWorkerKit& Kit, bool bGlows);
}
