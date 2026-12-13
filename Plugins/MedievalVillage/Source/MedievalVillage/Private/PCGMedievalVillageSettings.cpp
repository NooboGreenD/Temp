#include "PCGMedievalVillageSettings.h"

#include "MedievalVillageParameters.h"
#include "PCGContext.h"
#include "PCGElement.h"
#include "PCGPin.h"
#include "Data/PCGBasePointData.h"
#include "Metadata/PCGMetadata.h"
#include "Metadata/PCGMetadataAttributeTpl.h"
#include "GameFramework/Actor.h"

namespace
{
    using MedievalVillage::Layout::ERole;

    FSoftObjectPath PickMesh(const TSoftObjectPtr<UStaticMesh>& Custom, const TSoftObjectPtr<UStaticMesh>& Default, bool& bCustom)
    {
        bCustom = !Custom.IsNull();
        return (bCustom ? Custom : Default).ToSoftObjectPath();
    }

    FSoftObjectPath ResolveMesh(const UPCGMedievalVillageSettings& S, ERole Role, bool& bCustom)
    {
        bCustom = false;
        switch (Role)
        {
            case ERole::Ground: return PickMesh(S.GroundMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Road: return PickMesh(S.RoadMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Plaza: return PickMesh(S.PlazaMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::House: return PickMesh(S.HouseMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Wall: return PickMesh(S.WallMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Roof: return PickMesh(S.RoofMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Timber:
            case ERole::Door:
            case ERole::Window:
            case ERole::WellPost:
            case ERole::FencePost: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCubeMesh, bCustom);
            case ERole::Tower: return PickMesh(S.TowerMesh, S.DefaultCubeMesh, bCustom);
            case ERole::TowerWall: return PickMesh(S.WallMesh, S.DefaultCubeMesh, bCustom);
            case ERole::TowerRoof: return PickMesh(S.TowerRoofMesh, S.DefaultConeMesh, bCustom);
            case ERole::Well: return PickMesh(S.WellMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::WellBase:
            case ERole::WellWater: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCylinderMesh, bCustom);
            case ERole::WellRoof: return PickMesh(S.TowerRoofMesh, S.DefaultConeMesh, bCustom);
            case ERole::Tree: return PickMesh(S.TreeMesh, S.DefaultConeMesh, bCustom);
            case ERole::Trunk: return PickMesh(S.TrunkMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Canopy: return PickMesh(S.CanopyMesh, S.DefaultConeMesh, bCustom);
            case ERole::Fence: return PickMesh(S.FenceMesh, S.DefaultCubeMesh, bCustom);
            case ERole::FenceRail: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCubeMesh, bCustom);
            case ERole::Prop:
            case ERole::Crate: return PickMesh(S.PropMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Barrel: return PickMesh(S.PropMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::CityWall: return PickMesh(S.CityWallMesh.IsNull() ? S.WallMesh : S.CityWallMesh, S.DefaultCubeMesh, bCustom);
            case ERole::CityGate: return PickMesh(S.CityGateMesh, S.DefaultCubeMesh, bCustom);
            case ERole::CityTower: return PickMesh(S.CityTowerMesh.IsNull() ? S.TowerMesh : S.CityTowerMesh, S.DefaultCubeMesh, bCustom);
            case ERole::DistrictPlaza: return PickMesh(S.DistrictPlazaMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Landmark: return PickMesh(S.LandmarkMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Rail: return PickMesh(S.RailMesh, S.DefaultCubeMesh, bCustom);
            case ERole::RailSleeper: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCubeMesh, bCustom);
            case ERole::Water: return PickMesh(S.WaterMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Bridge: return PickMesh(S.BridgeMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Dock: return PickMesh(S.DockMesh, S.DefaultCubeMesh, bCustom);
            case ERole::MarketStall: return PickMesh(S.MarketStallMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Chapel: return PickMesh(S.ChapelMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Industrial: return PickMesh(S.IndustrialMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Civic: return PickMesh(S.CivicMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Vein: return PickMesh(S.VeinMesh, S.DefaultConeMesh, bCustom);
            case ERole::CanalBank: return PickMesh(S.CanalBankMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Terrace: return PickMesh(S.TerraceMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Station: return PickMesh(S.StationMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Platform: return PickMesh(S.RoadMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Crane: return PickMesh(S.CraneMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Kiln: return PickMesh(S.KilnMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Field: return PickMesh(S.GroundMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Boardwalk: return PickMesh(S.DockMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Mast: return PickMesh(S.MastMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::MetalCore: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCylinderMesh, bCustom);
            case ERole::Cistern:
            case ERole::Oko: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCylinderMesh, bCustom);
            case ERole::Ferry: return PickMesh(S.DockMesh, S.DefaultCubeMesh, bCustom);
            case ERole::FireRedoubt: return PickMesh(S.FireRedoubtMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Spire: return PickMesh(S.SpireMesh, S.DefaultConeMesh, bCustom);
            case ERole::Mill: return PickMesh(S.MillMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Mine: return PickMesh(S.MineMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Hospital: return PickMesh(S.HospitalMesh, S.DefaultCubeMesh, bCustom);
            case ERole::VeinRoot: return PickMesh(TSoftObjectPtr<UStaticMesh>{}, S.DefaultCubeMesh, bCustom);
            case ERole::Ice: return PickMesh(S.WaterMesh, S.DefaultCubeMesh, bCustom);
            case ERole::Lake: return PickMesh(S.WaterMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Island: return PickMesh(S.GroundMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Stilt: return PickMesh(S.TrunkMesh, S.DefaultCylinderMesh, bCustom);
            case ERole::Mushroom: return PickMesh(S.CanopyMesh, S.DefaultConeMesh, bCustom);
            default: return {};
        }
    }

    FSoftObjectPath ResolveMaterial(const UPCGMedievalVillageSettings& S, ERole Role, bool bCustomMesh)
    {
        if (!S.UseDefaultMaterials || bCustomMesh)
        {
            return {};
        }

        switch (Role)
        {
            case ERole::Ground: return S.GroundMaterial.ToSoftObjectPath();
            case ERole::Road:
            case ERole::Plaza:
            case ERole::DistrictPlaza:
            case ERole::Platform: return S.RoadMaterial.ToSoftObjectPath();
            case ERole::Wall:
            case ERole::Chapel:
            case ERole::Civic:
            case ERole::Station:
            case ERole::Hospital: return S.PlasterMaterial.ToSoftObjectPath();
            case ERole::Roof:
            case ERole::TowerRoof:
            case ERole::WellRoof: return S.RoofMaterial.ToSoftObjectPath();
            case ERole::Timber:
            case ERole::Door:
            case ERole::Trunk:
            case ERole::WellPost:
            case ERole::Fence:
            case ERole::FenceRail:
            case ERole::FencePost:
            case ERole::Prop:
            case ERole::Crate:
            case ERole::Barrel:
            case ERole::RailSleeper:
            case ERole::CityGate:
            case ERole::Bridge:
            case ERole::Dock:
            case ERole::Boardwalk:
            case ERole::Stilt:
            case ERole::Ferry: return S.WoodMaterial.ToSoftObjectPath();
            case ERole::Window: return S.WindowMaterial.ToSoftObjectPath();
            case ERole::TowerWall:
            case ERole::WellBase:
            case ERole::CityWall:
            case ERole::CityTower:
            case ERole::Landmark:
            case ERole::CanalBank:
            case ERole::Terrace:
            case ERole::FireRedoubt:
            case ERole::Spire:
            case ERole::Mill:
            case ERole::Mine:
            case ERole::Cistern: return S.StoneMaterial.ToSoftObjectPath();
            case ERole::Canopy: return S.LeavesMaterial.ToSoftObjectPath();
            case ERole::WellWater:
            case ERole::Water:
            case ERole::Ice:
            case ERole::Lake: return S.WaterMaterial.ToSoftObjectPath();
            case ERole::Rail:
            case ERole::Industrial:
            case ERole::Crane:
            case ERole::Kiln:
            case ERole::Mast:
            case ERole::MetalCore:
            case ERole::Oko: return S.MetalMaterial.ToSoftObjectPath();
            case ERole::MarketStall:
            case ERole::Mushroom: return S.RoofMaterial.ToSoftObjectPath();
            case ERole::Vein:
            case ERole::VeinRoot: return S.VeinMaterial.ToSoftObjectPath();
            case ERole::Field:
            case ERole::Island: return S.GroundMaterial.ToSoftObjectPath();
            default: return {};
        }
    }

    MedievalVillage::Layout::FSettings ToLayoutSettings(const UPCGMedievalVillageSettings& S, int32 Seed)
    {
        MedievalVillage::Layout::FSettings Out;
        Out.Format = static_cast<MedievalVillage::Layout::EFormat>(static_cast<uint8>(S.SettlementFormat));
        Out.HouseCount = S.HouseCount;
        Out.TreeCount = S.TreeCount;
        Out.Radius = S.VillageRadius;
        Out.HouseScale = S.HouseScale;
        Out.TreeScale = S.TreeScale;
        Out.TowerScale = S.TowerScale;
        Out.WellScale = S.WellScale;
        Out.FenceScale = S.FenceScale;
        Out.Seed = Seed;
        Out.bGround = S.IncludeGround;
        Out.bRoads = S.IncludeRoads;
        Out.bTower = S.IncludeTower;
        Out.bWell = S.IncludeWell;
        Out.bTrees = S.IncludeTrees;
        Out.bFences = S.IncludeFences;
        Out.bProps = S.IncludeProps;
        Out.bDetails = S.IncludeDetails;
        Out.bHouseWhole = !S.HouseMesh.IsNull();
        Out.bTowerWhole = !S.TowerMesh.IsNull();
        Out.bWellWhole = !S.WellMesh.IsNull();
        Out.bTreeWhole = !S.TreeMesh.IsNull();
        Out.bFenceWhole = !S.FenceMesh.IsNull();
        Out.DistrictCount = S.DistrictCount;
        Out.CityFloors = S.CityFloors;
        Out.StreetWidth = S.StreetWidth;
        Out.LayoutJitter = S.LayoutJitter;
        Out.bCityWalls = S.IncludeCityWalls;
        Out.bCityLandmarks = S.IncludeCityLandmarks;
        Out.bWater = S.IncludeWater;
        Out.bRail = S.IncludeRail;
        Out.bVeins = S.IncludeVeins;
        Out.bLandmarkWhole = !S.LandmarkMesh.IsNull();
        Out.bStationWhole = !S.StationMesh.IsNull();
        Out.bCraneWhole = !S.CraneMesh.IsNull();
        Out.bKilnWhole = !S.KilnMesh.IsNull();
        Out.bMastWhole = !S.MastMesh.IsNull();
        Out.bFireRedoubtWhole = !S.FireRedoubtMesh.IsNull();
        Out.bSpireWhole = !S.SpireMesh.IsNull();
        Out.bMillWhole = !S.MillMesh.IsNull();
        Out.bMineWhole = !S.MineMesh.IsNull();
        Out.bHospitalWhole = !S.HospitalMesh.IsNull();
        return Out;
    }

    class FMedievalVillageElement : public IPCGElement
    {
    protected:
        virtual bool ExecuteInternal(FPCGContext* Context) const override
        {
            check(Context);
            const UPCGMedievalVillageSettings* Settings = Context->GetInputSettings<UPCGMedievalVillageSettings>();
            if (!Settings)
            {
                return true;
            }

            FTransform SourceTransform = FTransform::Identity;
            int32 Seed = Settings->Seed;
            if (const IPCGGraphExecutionSource* ExecutionSource = Context->ExecutionSource.Get())
            {
                SourceTransform = ExecutionSource->GetExecutionState().GetTransform();
                Seed = ExecutionSource->GetExecutionState().GetSeed();
            }

            TArray<MedievalVillage::Layout::FItem> Items;
            MedievalVillage::Layout::Build(ToLayoutSettings(*Settings, Seed), [&Items](const MedievalVillage::Layout::FItem& Item)
            {
                Items.Add(Item);
            });

            UPCGBasePointData* PointData = FPCGContext::NewPointData_AnyThread(Context);
            check(PointData);
            PointData->TargetActor = Context->GetTypedExecutionTarget<AActor>();
            PointData->SetNumPoints(Items.Num(), false);
            PointData->AllocateProperties(EPCGPointNativeProperties::All);

            UPCGMetadata* Metadata = PointData->Metadata;
            check(Metadata);
            FPCGMetadataAttribute<FSoftObjectPath>* MeshAttribute = Metadata->CreateAttribute<FSoftObjectPath>(MedievalVillage::Parameters::MeshAttribute, FSoftObjectPath{}, false, true);
            FPCGMetadataAttribute<FSoftObjectPath>* MaterialAttribute = Metadata->CreateAttribute<FSoftObjectPath>(MedievalVillage::Parameters::MaterialAttribute, FSoftObjectPath{}, false, true);
            FPCGMetadataAttribute<FName>* RoleAttribute = Metadata->CreateAttribute<FName>(MedievalVillage::Parameters::RoleAttribute, NAME_None, false, true);
            FPCGMetadataAttribute<int32>* ItemSeedAttribute = Metadata->CreateAttribute<int32>(MedievalVillage::Parameters::ItemSeedAttribute, 0, false, true);
            FPCGMetadataAttribute<int32>* DistrictAttribute = Metadata->CreateAttribute<int32>(MedievalVillage::Parameters::DistrictAttribute, 0, false, true);
            check(MeshAttribute && MaterialAttribute && RoleAttribute && ItemSeedAttribute && DistrictAttribute);

            auto Transforms = PointData->GetTransformValueRange(false);
            auto Densities = PointData->GetDensityValueRange(false);
            auto BoundsMin = PointData->GetBoundsMinValueRange(false);
            auto BoundsMax = PointData->GetBoundsMaxValueRange(false);
            auto Steepness = PointData->GetSteepnessValueRange(false);
            auto Colors = PointData->GetColorValueRange(false);
            auto Seeds = PointData->GetSeedValueRange(false);
            auto Entries = PointData->GetMetadataEntryValueRange(false);

            for (int32 Index = 0; Index < Items.Num(); ++Index)
            {
                const MedievalVillage::Layout::FItem& Item = Items[Index];
                const FVector Location(Item.Location.X, Item.Location.Y, Item.Location.Z);
                const FVector Scale(Item.Scale.X, Item.Scale.Y, Item.Scale.Z);
                const FTransform Local(FRotator(Item.Pitch, Item.Yaw, Item.Roll), Location, Scale);
                Transforms[Index] = Local * SourceTransform;
                Densities[Index] = 1.0f;
                BoundsMin[Index] = FVector(-50.0f);
                BoundsMax[Index] = FVector(50.0f);
                Steepness[Index] = 1.0f;
                Colors[Index] = FVector4::One();
                Seeds[Index] = Item.Seed;

                PCGMetadataEntryKey Entry = PCGInvalidEntryKey;
                Metadata->InitializeOnSet(Entry);
                Entries[Index] = Entry;

                bool bCustomMesh = false;
                const FSoftObjectPath Mesh = ResolveMesh(*Settings, Item.Role, bCustomMesh);
                MeshAttribute->SetValue(Entry, Mesh);
                MaterialAttribute->SetValue(Entry, ResolveMaterial(*Settings, Item.Role, bCustomMesh));
                RoleAttribute->SetValue(Entry, FName(MedievalVillage::Layout::RoleName(Item.Role)));
                ItemSeedAttribute->SetValue(Entry, Item.Seed);
                DistrictAttribute->SetValue(Entry, Item.District);
            }

            FPCGTaggedData& Output = Context->OutputData.TaggedData.Emplace_GetRef();
            Output.Data = PointData;
            Output.Pin = PCGPinConstants::DefaultOutputLabel;
            return true;
        }

        // The execution source transform and target actor are dependencies of this node.
        virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
    };
}

UPCGMedievalVillageSettings::UPCGMedievalVillageSettings()
{
    DefaultCubeMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MedievalVillage::Parameters::EngineCube));
    DefaultCylinderMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MedievalVillage::Parameters::EngineCylinder));
    DefaultConeMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(MedievalVillage::Parameters::EngineCone));
    PlasterMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialPlaster));
    RoofMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialRoof));
    WoodMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialWood));
    StoneMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialStone));
    GroundMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialGround));
    RoadMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialRoad));
    LeavesMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialLeaves));
    WaterMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialWater));
    MetalMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialMetal));
    VeinMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialVein));
    WindowMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(MedievalVillage::Parameters::MaterialWindow));
}

TArray<FPCGPinProperties> UPCGMedievalVillageSettings::OutputPinProperties() const
{
    return { FPCGPinProperties(PCGPinConstants::DefaultOutputLabel, EPCGDataType::Point) };
}

FPCGElementPtr UPCGMedievalVillageSettings::CreateElement() const
{
    return MakeShared<FMedievalVillageElement>();
}
