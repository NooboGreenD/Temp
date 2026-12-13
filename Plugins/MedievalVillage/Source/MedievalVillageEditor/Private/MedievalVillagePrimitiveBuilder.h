#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMesh;

enum class EVillagePrimitive : uint8
{
    Cube,
    Cylinder,
    Cone
};

namespace MedievalVillageEditor
{
    bool BuildPrimitive(UStaticMesh* Mesh, EVillagePrimitive Primitive, UMaterialInterface* Material);
}
