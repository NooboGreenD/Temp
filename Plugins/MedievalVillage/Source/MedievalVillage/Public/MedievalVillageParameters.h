#pragma once

#include "CoreMinimal.h"

namespace MedievalVillage::Parameters
{
    inline const FName SettlementFormat = TEXT("SettlementFormat");
    inline const FName DistrictCount = TEXT("DistrictCount");
    inline const FName CityFloors = TEXT("CityFloors");
    inline const FName StreetWidth = TEXT("StreetWidth");
    inline const FName LayoutJitter = TEXT("LayoutJitter");
    inline const FName IncludeCityWalls = TEXT("IncludeCityWalls");
    inline const FName IncludeCityLandmarks = TEXT("IncludeCityLandmarks");
    inline const FName IncludeWater = TEXT("IncludeWater");
    inline const FName IncludeRail = TEXT("IncludeRail");
    inline const FName IncludeVeins = TEXT("IncludeVeins");
    inline const FName HouseCount = TEXT("HouseCount");
    inline const FName TreeCount = TEXT("TreeCount");
    inline const FName VillageRadius = TEXT("VillageRadius");
    inline const FName HouseScale = TEXT("HouseScale");
    inline const FName TreeScale = TEXT("TreeScale");
    inline const FName TowerScale = TEXT("TowerScale");
    inline const FName WellScale = TEXT("WellScale");
    inline const FName FenceScale = TEXT("FenceScale");
    inline const FName IncludeGround = TEXT("IncludeGround");
    inline const FName IncludeRoads = TEXT("IncludeRoads");
    inline const FName IncludeTower = TEXT("IncludeTower");
    inline const FName IncludeWell = TEXT("IncludeWell");
    inline const FName IncludeTrees = TEXT("IncludeTrees");
    inline const FName IncludeFences = TEXT("IncludeFences");
    inline const FName IncludeProps = TEXT("IncludeProps");
    inline const FName IncludeDetails = TEXT("IncludeDetails");
    inline const FName UseDefaultMaterials = TEXT("UseDefaultMaterials");
    inline const FName HouseMesh = TEXT("HouseMesh");
    inline const FName WallMesh = TEXT("WallMesh");
    inline const FName RoofMesh = TEXT("RoofMesh");
    inline const FName TowerMesh = TEXT("TowerMesh");
    inline const FName TowerRoofMesh = TEXT("TowerRoofMesh");
    inline const FName WellMesh = TEXT("WellMesh");
    inline const FName TreeMesh = TEXT("TreeMesh");
    inline const FName TrunkMesh = TEXT("TrunkMesh");
    inline const FName CanopyMesh = TEXT("CanopyMesh");
    inline const FName FenceMesh = TEXT("FenceMesh");
    inline const FName PropMesh = TEXT("PropMesh");
    inline const FName GroundMesh = TEXT("GroundMesh");
    inline const FName RoadMesh = TEXT("RoadMesh");
    inline const FName PlazaMesh = TEXT("PlazaMesh");

    inline const FName CityWallMesh = TEXT("CityWallMesh");
    inline const FName CityGateMesh = TEXT("CityGateMesh");
    inline const FName CityTowerMesh = TEXT("CityTowerMesh");
    inline const FName DistrictPlazaMesh = TEXT("DistrictPlazaMesh");
    inline const FName LandmarkMesh = TEXT("LandmarkMesh");
    inline const FName ChapelMesh = TEXT("ChapelMesh");
    inline const FName IndustrialMesh = TEXT("IndustrialMesh");
    inline const FName CivicMesh = TEXT("CivicMesh");
    inline const FName WaterMesh = TEXT("WaterMesh");
    inline const FName BridgeMesh = TEXT("BridgeMesh");
    inline const FName DockMesh = TEXT("DockMesh");
    inline const FName RailMesh = TEXT("RailMesh");
    inline const FName MarketStallMesh = TEXT("MarketStallMesh");
    inline const FName VeinMesh = TEXT("VeinMesh");
    inline const FName CanalBankMesh = TEXT("CanalBankMesh");
    inline const FName TerraceMesh = TEXT("TerraceMesh");
    inline const FName StationMesh = TEXT("StationMesh");
    inline const FName CraneMesh = TEXT("CraneMesh");
    inline const FName KilnMesh = TEXT("KilnMesh");
    inline const FName MastMesh = TEXT("MastMesh");
    inline const FName FireRedoubtMesh = TEXT("FireRedoubtMesh");
    inline const FName SpireMesh = TEXT("SpireMesh");
    inline const FName MillMesh = TEXT("MillMesh");
    inline const FName MineMesh = TEXT("MineMesh");
    inline const FName HospitalMesh = TEXT("HospitalMesh");

    inline const FName MeshAttribute = TEXT("Mesh");
    inline const FName MaterialAttribute = TEXT("Material");
    inline const FName RoleAttribute = TEXT("VillageRole");
    inline const FName ItemSeedAttribute = TEXT("VillageItemSeed");
    inline const FName DistrictAttribute = TEXT("VillageDistrict");

    inline const TCHAR* AssetRoot = TEXT("/Game/MedievalVillage");
    inline const TCHAR* GraphPackage = TEXT("/Game/MedievalVillage/PCG_MedievalVillage");
    inline const TCHAR* GraphObject = TEXT("/Game/MedievalVillage/PCG_MedievalVillage.PCG_MedievalVillage");
    inline const TCHAR* BlueprintPackage = TEXT("/Game/MedievalVillage/BP_MedievalVillage");
    inline const TCHAR* BlueprintObject = TEXT("/Game/MedievalVillage/BP_MedievalVillage.BP_MedievalVillage");

    inline const TCHAR* EngineCube = TEXT("/Engine/BasicShapes/Cube.Cube");
    inline const TCHAR* EngineCylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
    inline const TCHAR* EngineCone = TEXT("/Engine/BasicShapes/Cone.Cone");
    inline const TCHAR* FallbackCube = TEXT("/Game/MedievalVillage/Meshes/SM_VillageCube.SM_VillageCube");
    inline const TCHAR* FallbackCylinder = TEXT("/Game/MedievalVillage/Meshes/SM_VillageCylinder.SM_VillageCylinder");
    inline const TCHAR* FallbackCone = TEXT("/Game/MedievalVillage/Meshes/SM_VillageCone.SM_VillageCone");

    inline const TCHAR* MaterialPlaster = TEXT("/Game/MedievalVillage/Materials/M_VillagePlaster.M_VillagePlaster");
    inline const TCHAR* MaterialRoof = TEXT("/Game/MedievalVillage/Materials/M_VillageRoof.M_VillageRoof");
    inline const TCHAR* MaterialWood = TEXT("/Game/MedievalVillage/Materials/M_VillageWood.M_VillageWood");
    inline const TCHAR* MaterialStone = TEXT("/Game/MedievalVillage/Materials/M_VillageStone.M_VillageStone");
    inline const TCHAR* MaterialGround = TEXT("/Game/MedievalVillage/Materials/M_VillageGround.M_VillageGround");
    inline const TCHAR* MaterialRoad = TEXT("/Game/MedievalVillage/Materials/M_VillageRoad.M_VillageRoad");
    inline const TCHAR* MaterialLeaves = TEXT("/Game/MedievalVillage/Materials/M_VillageLeaves.M_VillageLeaves");
    inline const TCHAR* MaterialWater = TEXT("/Game/MedievalVillage/Materials/M_VillageWater.M_VillageWater");
    inline const TCHAR* MaterialMetal = TEXT("/Game/MedievalVillage/Materials/M_VillageMetal.M_VillageMetal");
    inline const TCHAR* MaterialVein = TEXT("/Game/MedievalVillage/Materials/M_VillageVein.M_VillageVein");
    inline const TCHAR* MaterialWindow = TEXT("/Game/MedievalVillage/Materials/M_VillageWindow.M_VillageWindow");
}
