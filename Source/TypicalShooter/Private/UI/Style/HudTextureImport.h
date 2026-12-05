// Editor-only (ImportHudAssets commandlet): imports a PNG from SourceArt/ as a crisp UI texture - nearest filtering,
// no mips, UI group, never streamed, uncompressed (pixel art).

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

class UTexture2D;

namespace HudTextureImport
{
	/** SourceFile is relative to the project dir; returns the saved texture or null. */
	UTexture2D* Import(const TCHAR* SourceFile, const TCHAR* PackagePath);
}

#endif
