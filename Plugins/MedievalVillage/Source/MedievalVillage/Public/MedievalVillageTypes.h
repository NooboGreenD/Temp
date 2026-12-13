#pragma once

#include "CoreMinimal.h"
#include "MedievalVillageTypes.generated.h"

/** Keep numeric values synchronized with MedievalVillage::Layout::EFormat. */
UENUM(BlueprintType)
enum class EVillageSettlementFormat : uint8
{
    VillageRing = 0 UMETA(DisplayName = "Village | Ring / palisade"),
    VillageStation = 1 UMETA(DisplayName = "Village | Railway station / linear"),
    VillageClearing = 2 UMETA(DisplayName = "Village | Forest clearing"),
    VillageRiver = 3 UMETA(DisplayName = "Village | River / timber landing"),
    VillageMarsh = 4 UMETA(DisplayName = "Village | Marsh / polygonal boardwalk"),
    VillageHill = 5 UMETA(DisplayName = "Village | Hill / mill hamlet"),
    TownGrid = 6 UMETA(DisplayName = "Town | Grid / market square"),
    TownFort = 7 UMETA(DisplayName = "Town | Fortress / station"),
    TownMarket = 8 UMETA(DisplayName = "Town | Caravan / square market"),
    TownIndustrial = 9 UMETA(DisplayName = "Town | Industrial / factory grid"),
    CityGrid = 10 UMETA(DisplayName = "City | Grid / civic plaza"),
    CityRadial = 11 UMETA(DisplayName = "City | Radial / eight spokes"),
    CityConcentric = 12 UMETA(DisplayName = "City | Concentric / triple walls"),
    CityCanal = 13 UMETA(DisplayName = "City | Canal fan / harbor"),
    CityIslands = 14 UMETA(DisplayName = "City | Islands / two waterways"),
    CityTerraces = 15 UMETA(DisplayName = "City | Terraces / vertical"),
    CityTwoShores = 16 UMETA(DisplayName = "City | Two shores / bridge"),
    CityGlacier = 17 UMETA(DisplayName = "City | Glacier / parallel trenches"),
    CityCapital = 18 UMETA(DisplayName = "City | Capital / rings and spokes"),
    CityHarbor = 19 UMETA(DisplayName = "City | Harbor / two levels"),
    CityShrineRing = 20 UMETA(DisplayName = "City | Shrine ring / sixteen chapels"),
    TownDunes = 21 UMETA(DisplayName = "Town | Dunes / ring galleries"),
    TownMushroom = 22 UMETA(DisplayName = "Town | Lowlands / mushroom ring")
};
