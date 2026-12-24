// A problem of an asset told to the developer by its validation. The text stays in the code, like a log message
// (Docs/Conventions.md); the constants guard skips the arguments of PROBLEM_TEXT.

#pragma once

#include "CoreMinimal.h"

/** FString of a problem: PROBLEM_TEXT(TEXT("Level %d has no biome"), Index). Only for validation. */
#define PROBLEM_TEXT(Format, ...) FString::Printf(Format, ##__VA_ARGS__)
