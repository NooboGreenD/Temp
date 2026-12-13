#pragma once

#include "PCGSettings.h"
#include "MedievalVillageLayout.h"
#include "MedievalVillageTypes.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SoftObjectPtr.h"
#include "PCGMedievalVillageSettings.generated.h"

/** Creates deterministic, world-space points for a medieval village. */
UCLASS(BlueprintType, ClassGroup = (Procedural), meta = (DisplayName = "Medieval Village Layout"))
class MEDIEVALVILLAGE_API UPCGMedievalVillageSettings : public UPCGSettings
{
    GENERATED_BODY()

public:
    UPCGMedievalVillageSettings();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable))
    EVillageSettlementFormat SettlementFormat = EVillageSettlementFormat::VillageRing;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "-1", ClampMax = "160", UIMin = "0", UIMax = "160"))
    int32 HouseCount = -1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "0", ClampMax = "100", UIMin = "0", UIMax = "100"))
    int32 TreeCount = 12;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "-1", ClampMax = "100000", UIMin = "1000", UIMax = "10000", Units = "cm"))
    float VillageRadius = -1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "0", ClampMax = "8", UIMin = "0", UIMax = "8"))
    int32 DistrictCount = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "1", ClampMax = "8", UIMin = "1", UIMax = "8"))
    int32 CityFloors = 3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "80", ClampMax = "600", UIMin = "80", UIMax = "600", Units = "cm"))
    float StreetWidth = 180.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Layout", meta = (PCG_Overridable, ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
    float LayoutJitter = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Scale", meta = (PCG_Overridable, ClampMin = "0.5", ClampMax = "2", UIMin = "0.5", UIMax = "2"))
    float HouseScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Scale", meta = (PCG_Overridable, ClampMin = "0.5", ClampMax = "2", UIMin = "0.5", UIMax = "2"))
    float TreeScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Scale", meta = (PCG_Overridable, ClampMin = "0.5", ClampMax = "2", UIMin = "0.5", UIMax = "2"))
    float TowerScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Scale", meta = (PCG_Overridable, ClampMin = "0.5", ClampMax = "2", UIMin = "0.5", UIMax = "2"))
    float WellScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Scale", meta = (PCG_Overridable, ClampMin = "0.5", ClampMax = "2", UIMin = "0.5", UIMax = "2"))
    float FenceScale = 1.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeGround = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeRoads = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeTower = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeWell = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeTrees = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeFences = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeProps = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeDetails = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeCityWalls = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeCityLandmarks = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeWater = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeRail = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool IncludeVeins = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Features", meta = (PCG_Overridable))
    bool UseDefaultMaterials = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> HouseMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> WallMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> RoofMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> TowerMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> TowerRoofMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> WellMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> TreeMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> TrunkMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CanopyMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> FenceMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> PropMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> GroundMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> RoadMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> PlazaMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CityWallMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CityGateMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CityTowerMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> DistrictPlazaMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> LandmarkMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> ChapelMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> IndustrialMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CivicMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> WaterMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> BridgeMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> DockMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> RailMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> MarketStallMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> VeinMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CanalBankMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> TerraceMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> StationMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> CraneMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> KilnMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> MastMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> FireRedoubtMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> SpireMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> MillMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> MineMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village|City Meshes", meta = (PCG_Overridable))
    TSoftObjectPtr<UStaticMesh> HospitalMesh;

    UPROPERTY(EditAnywhere, Category = "Village|Defaults", meta = (DisplayName = "Cube (default)"))
    TSoftObjectPtr<UStaticMesh> DefaultCubeMesh;

    UPROPERTY(EditAnywhere, Category = "Village|Defaults", meta = (DisplayName = "Cylinder (default)"))
    TSoftObjectPtr<UStaticMesh> DefaultCylinderMesh;

    UPROPERTY(EditAnywhere, Category = "Village|Defaults", meta = (DisplayName = "Cone (default)"))
    TSoftObjectPtr<UStaticMesh> DefaultConeMesh;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> PlasterMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> RoofMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> WoodMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> StoneMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> GroundMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> RoadMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> LeavesMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> WaterMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> MetalMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> VeinMaterial;

    UPROPERTY(EditAnywhere, Category = "Village|Default Materials")
    TSoftObjectPtr<UMaterialInterface> WindowMaterial;

    virtual bool UseSeed() const override { return true; }
    virtual bool CanCullTaskIfUnwired() const override { return false; }

protected:
    virtual TArray<FPCGPinProperties> InputPinProperties() const override { return {}; }
    virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
    virtual FPCGElementPtr CreateElement() const override;

#if WITH_EDITOR
    virtual FName GetDefaultNodeName() const override { return TEXT("MedievalVillageLayout"); }
    virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("MedievalVillage", "LayoutNode", "Medieval Village Layout"); }
    virtual FText GetNodeTooltipText() const override { return NSLOCTEXT("MedievalVillage", "LayoutNodeTooltip", "Creates deterministic medieval villages, towns and cities from primitive static meshes; mesh paths and material paths are written to point attributes."); }
    virtual FLinearColor GetNodeTitleColor() const override { return FLinearColor(0.60f, 0.26f, 0.12f); }
#endif
};
