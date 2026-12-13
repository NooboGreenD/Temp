#pragma once

#include "CoreMinimal.h"

/** Creates missing project assets without overwriting existing user assets. */
class MEDIEVALVILLAGEEDITOR_API FMedievalVillageAssetBuilder
{
public:
    static bool CreateAssets(bool bVerbose = true);
    static bool HasProjectAssets();
};
