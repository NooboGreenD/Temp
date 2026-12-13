#include "MedievalVillageActor.h"

#include "MedievalVillageLayout.h"
#include "MedievalVillageParameters.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Misc/CoreMisc.h"
#include "StructUtils/PropertyBag.h"

DEFINE_LOG_CATEGORY_STATIC(LogMedievalVillage, Log, All);

namespace
{
    template <typename T>
    bool SetParameterIfPresent(UPCGGraphInstance* Graph, const FName Name, const T& Value)
    {
        if (!Graph || !Graph->GetUserParametersStruct() || !Graph->GetUserParametersStruct()->FindPropertyDescByName(Name))
        {
            return false;
        }

        const auto Current = Graph->GetGraphParameter<T>(Name);
        if (!Current.HasError() && Current.GetValue() == Value)
        {
            return true;
        }

        return Graph->SetGraphParameter(Name, Value) == EPropertyBagResult::Success;
    }

    bool SetFormatParameter(UPCGGraphInstance* Graph, const FName Name, EVillageSettlementFormat Value)
    {
        if (!Graph || !Graph->GetUserParametersStruct() || !Graph->GetUserParametersStruct()->FindPropertyDescByName(Name)) return false;
        const auto Current = Graph->GetUserParametersStruct()->GetValueEnum<EVillageSettlementFormat>(Name);
        if (!Current.HasError() && Current.GetValue() == Value) return true;
        return Graph->SetGraphParameter(Name, static_cast<uint64>(Value), StaticEnum<EVillageSettlementFormat>()) == EPropertyBagResult::Success;
    }

    MedievalVillage::Layout::FSettings ActorSettings(const AMedievalVillageActor& Actor)
    {
        MedievalVillage::Layout::FSettings Out;
        Out.Format = static_cast<MedievalVillage::Layout::EFormat>(static_cast<uint8>(Actor.SettlementFormat));
        Out.HouseCount = Actor.HouseCount;
        Out.TreeCount = Actor.TreeCount;
        Out.Radius = Actor.VillageRadius;
        Out.HouseScale = Actor.HouseScale;
        Out.TreeScale = Actor.TreeScale;
        Out.TowerScale = Actor.TowerScale;
        Out.WellScale = Actor.WellScale;
        Out.FenceScale = Actor.FenceScale;
        Out.Seed = Actor.Seed;
        Out.bGround = Actor.bIncludeGround;
        Out.bRoads = Actor.bIncludeRoads;
        Out.bTower = Actor.bIncludeTower;
        Out.bWell = Actor.bIncludeWell;
        Out.bTrees = Actor.bIncludeTrees;
        Out.bFences = Actor.bIncludeFences;
        Out.bProps = Actor.bIncludeProps;
        Out.bDetails = Actor.bIncludeDetails;
        Out.bHouseWhole = !Actor.HouseMesh.IsNull();
        Out.bTowerWhole = !Actor.TowerMesh.IsNull();
        Out.bWellWhole = !Actor.WellMesh.IsNull();
        Out.bTreeWhole = !Actor.TreeMesh.IsNull();
        Out.bFenceWhole = !Actor.FenceMesh.IsNull();
        Out.DistrictCount = Actor.DistrictCount;
        Out.CityFloors = Actor.CityFloors;
        Out.StreetWidth = Actor.StreetWidth;
        Out.LayoutJitter = Actor.LayoutJitter;
        Out.bCityWalls = Actor.bIncludeCityWalls;
        Out.bCityLandmarks = Actor.bIncludeCityLandmarks;
        Out.bWater = Actor.bIncludeWater;
        Out.bRail = Actor.bIncludeRail;
        Out.bVeins = Actor.bIncludeVeins;
        Out.bLandmarkWhole = !Actor.LandmarkMesh.IsNull();
        Out.bStationWhole = !Actor.StationMesh.IsNull();
        Out.bCraneWhole = !Actor.CraneMesh.IsNull();
        Out.bKilnWhole = !Actor.KilnMesh.IsNull();
        Out.bMastWhole = !Actor.MastMesh.IsNull();
        Out.bFireRedoubtWhole = !Actor.FireRedoubtMesh.IsNull();
        Out.bSpireWhole = !Actor.SpireMesh.IsNull();
        Out.bMillWhole = !Actor.MillMesh.IsNull();
        Out.bMineWhole = !Actor.MineMesh.IsNull();
        Out.bHospitalWhole = !Actor.HospitalMesh.IsNull();
        return MedievalVillage::Layout::Sanitize(Out);
    }

    bool IsEditorWorld(const UWorld* World)
    {
#if WITH_EDITOR
        return World && World->WorldType == EWorldType::Editor;
#else
        return false;
#endif
    }
}

AMedievalVillageActor::AMedievalVillageActor()
{
    PrimaryActorTick.bCanEverTick = false;
    bRunConstructionScriptOnDrag = false;

    VillageBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("VillageBounds"));
    RootComponent = VillageBounds;
    VillageBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    VillageBounds->SetGenerateOverlapEvents(false);
    VillageBounds->SetMobility(EComponentMobility::Movable);
    VillageBounds->SetHiddenInGame(true);
    VillageBounds->ShapeColor = FColor(190, 115, 45);
    VillageBounds->bDrawOnlyIfSelected = true;
    VillageBounds->InitBoxExtent(FVector(2350.0f, 2350.0f, 850.0f));

    PCG = CreateDefaultSubobject<UPCGComponent>(TEXT("VillagePCG"));
    PCG->GenerationTrigger = EPCGComponentGenerationTrigger::GenerateOnDemand;
    PCG->Seed = Seed;
    PCG->bGenerateOnDropWhenTriggerOnDemand = false;
    PCG->bIsComponentPartitioned = false;
#if WITH_EDITORONLY_DATA
    PCG->bRegenerateInEditor = false;
#endif

    GraphAsset = TSoftObjectPtr<UPCGGraphInterface>(FSoftObjectPath(MedievalVillage::Parameters::GraphObject));
}

void AMedievalVillageActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (HasAnyFlags(RF_ClassDefaultObject))
    {
        return;
    }

    UpdateBounds();
    ConfigurePCG();
    if (bAutoGenerate && bGenerationEnabled)
    {
        RequestGeneration();
    }
}

void AMedievalVillageActor::BeginPlay()
{
    Super::BeginPlay();
    ConfigurePCG();
    if (bAutoGenerate && bGenerationEnabled)
    {
        RunGeneration();
    }
}

void AMedievalVillageActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
#if WITH_EDITOR
    if (bTickerScheduled)
    {
        FTSTicker::RemoveTicker(GenerationTicker);
        bTickerScheduled = false;
    }
#endif
    Super::EndPlay(EndPlayReason);
}

void AMedievalVillageActor::BeginDestroy()
{
#if WITH_EDITOR
    if (bTickerScheduled)
    {
        FTSTicker::RemoveTicker(GenerationTicker);
        bTickerScheduled = false;
    }
#endif
    Super::BeginDestroy();
}

#if WITH_EDITOR
void AMedievalVillageActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);
    if (PropertyChangedEvent.ChangeType == EPropertyChangeType::Interactive)
    {
        return;
    }

    UpdateBounds();
    ConfigurePCG();
    if (bAutoGenerate && bGenerationEnabled)
    {
        RequestGeneration();
    }
}

void AMedievalVillageActor::PostEditMove(bool bFinished)
{
    Super::PostEditMove(bFinished);
    if (bFinished && bAutoGenerate && bGenerationEnabled)
    {
        RequestGeneration();
    }
}
#endif

bool AMedievalVillageActor::ConfigurePCG()
{
    if (!PCG || GraphAsset.IsNull())
    {
        return false;
    }

    UPCGGraphInterface* Graph = GraphAsset.LoadSynchronous();
    if (!Graph)
    {
        return false;
    }

    if (UPCGGraphInstance* Instance = PCG->GetGraphInstance())
    {
        if (Instance->Graph != Graph)
        {
            PCG->SetGraphLocal(Graph);
        }
    }
    else
    {
        return false;
    }

    UPCGGraphInstance* Instance = PCG->GetGraphInstance();
    if (!Instance)
    {
        return false;
    }

    if (PCG->Seed != Seed)
    {
        PCG->Seed = Seed;
    }

    const MedievalVillage::Layout::FSettings Safe = ActorSettings(*this);

    SetFormatParameter(Instance, MedievalVillage::Parameters::SettlementFormat, static_cast<EVillageSettlementFormat>(static_cast<uint8>(Safe.Format)));
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::HouseCount, Safe.HouseCount);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TreeCount, Safe.TreeCount);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::VillageRadius, Safe.Radius);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::HouseScale, Safe.HouseScale);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TreeScale, Safe.TreeScale);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TowerScale, Safe.TowerScale);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::WellScale, Safe.WellScale);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::FenceScale, Safe.FenceScale);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::DistrictCount, Safe.DistrictCount);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CityFloors, Safe.CityFloors);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::StreetWidth, Safe.StreetWidth);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::LayoutJitter, Safe.LayoutJitter);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeCityWalls, bIncludeCityWalls);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeCityLandmarks, bIncludeCityLandmarks);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeWater, bIncludeWater);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeRail, bIncludeRail);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeVeins, bIncludeVeins);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeGround, bIncludeGround);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeRoads, bIncludeRoads);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeTower, bIncludeTower);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeWell, bIncludeWell);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeTrees, bIncludeTrees);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeFences, bIncludeFences);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeProps, bIncludeProps);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IncludeDetails, bIncludeDetails);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::UseDefaultMaterials, bUseDefaultMaterials);
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::HouseMesh, HouseMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::WallMesh, WallMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::RoofMesh, RoofMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TowerMesh, TowerMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TowerRoofMesh, TowerRoofMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::WellMesh, WellMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TreeMesh, TreeMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TrunkMesh, TrunkMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CanopyMesh, CanopyMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::FenceMesh, FenceMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::PropMesh, PropMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::GroundMesh, GroundMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::RoadMesh, RoadMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::PlazaMesh, PlazaMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CityWallMesh, CityWallMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CityGateMesh, CityGateMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CityTowerMesh, CityTowerMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::DistrictPlazaMesh, DistrictPlazaMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::LandmarkMesh, LandmarkMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::ChapelMesh, ChapelMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::IndustrialMesh, IndustrialMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CivicMesh, CivicMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::WaterMesh, WaterMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::BridgeMesh, BridgeMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::DockMesh, DockMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::RailMesh, RailMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::MarketStallMesh, MarketStallMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::VeinMesh, VeinMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CanalBankMesh, CanalBankMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::TerraceMesh, TerraceMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::StationMesh, StationMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::CraneMesh, CraneMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::KilnMesh, KilnMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::MastMesh, MastMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::FireRedoubtMesh, FireRedoubtMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::SpireMesh, SpireMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::MillMesh, MillMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::MineMesh, MineMesh.ToSoftObjectPath());
    SetParameterIfPresent(Instance, MedievalVillage::Parameters::HospitalMesh, HospitalMesh.ToSoftObjectPath());

    return true;
}

void AMedievalVillageActor::UpdateBounds()
{
    if (!VillageBounds)
    {
        return;
    }

    const MedievalVillage::Layout::FSettings Safe = ActorSettings(*this);
    const float Radius = Safe.Radius * 1.30f;
    float Height = FMath::Max(450.0f, 850.0f * Safe.TowerScale);
    Height = FMath::Max(Height, (400.0f + static_cast<float>(MedievalVillage::Layout::FloorsFor(Safe) - 1) * 265.0f) * Safe.HouseScale + 150.0f);
    if (Safe.Format == MedievalVillage::Layout::EFormat::CityTerraces) Height += 180.0f * static_cast<float>(FMath::Max(0, Safe.DistrictCount - 1));
    if (Safe.Format == MedievalVillage::Layout::EFormat::CityCapitalVertical) Height += 180.0f * static_cast<float>(MedievalVillage::Layout::CapitalTiers(Safe.DistrictCount) - 1);
    if (Safe.Format == MedievalVillage::Layout::EFormat::CityHarbor) Height += 240.0f;
    if (Safe.Format == MedievalVillage::Layout::EFormat::VillageMarsh) Height += 140.0f;
    if (Safe.bCityLandmarks)
    {
        if (Safe.Format == MedievalVillage::Layout::EFormat::TownKapishcheRing || Safe.Format == MedievalVillage::Layout::EFormat::TownKapishcheCamps) Height = FMath::Max(Height, 15000.0f);
        if (Safe.Format == MedievalVillage::Layout::EFormat::CityOkoCathedral) Height = FMath::Max(Height, 6000.0f);
        if (Safe.Format == MedievalVillage::Layout::EFormat::CityCapital || Safe.Format == MedievalVillage::Layout::EFormat::CityConcentric) Height = FMath::Max(Height, 12000.0f);
        if (Safe.Format == MedievalVillage::Layout::EFormat::CityCapitalVertical) Height = FMath::Max(Height, 9000.0f + 180.0f * static_cast<float>(MedievalVillage::Layout::CapitalTiers(Safe.DistrictCount) - 1));
        if (Safe.Format == MedievalVillage::Layout::EFormat::TownSteppeRing || Safe.Format == MedievalVillage::Layout::EFormat::VillageSteppeMill) Height = FMath::Max(Height, 6000.0f);
        if (Safe.Format == MedievalVillage::Layout::EFormat::CityHarbor || Safe.Format == MedievalVillage::Layout::EFormat::CityCanal || Safe.Format == MedievalVillage::Layout::EFormat::CityIslands) Height = FMath::Max(Height, 3500.0f);
    }
    VillageBounds->SetBoxExtent(FVector(Radius, Radius, Height), false);
}

void AMedievalVillageActor::RequestGeneration(bool bManual)
{
#if WITH_EDITOR
    if (IsEditorWorld(GetWorld()) && !bIsEditorPreviewActor && !HasAnyFlags(RF_ClassDefaultObject))
    {
        if (bTickerScheduled)
        {
            if (bManual)
            {
                bManualGenerationPending = true;
            }
            return;
        }

        bManualGenerationPending = bManual;
        bTickerScheduled = true;
        GenerationAttempts = 0;
        const TWeakObjectPtr<AMedievalVillageActor> WeakThis(this);
        GenerationTicker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakThis](float)
        {
            AMedievalVillageActor* Actor = WeakThis.Get();
            if (!Actor || !IsValid(Actor))
            {
                return false;
            }

            if (!Actor->bGenerationEnabled || (!Actor->bAutoGenerate && !Actor->bManualGenerationPending))
            {
                Actor->bTickerScheduled = false;
                Actor->bManualGenerationPending = false;
                return false;
            }

            if (!Actor->ConfigurePCG())
            {
                if (++Actor->GenerationAttempts < 20)
                {
                    return true;
                }
                UE_LOG(LogMedievalVillage, Warning, TEXT("PCG graph is missing. Run Village.CreateAssets in the editor console, then click Generate Village."));
                Actor->bTickerScheduled = false;
                Actor->bManualGenerationPending = false;
                return false;
            }

            if (Actor->PCG->IsGenerating() || Actor->PCG->IsCleaningUp())
            {
                return true;
            }

            Actor->bTickerScheduled = false;
            Actor->bManualGenerationPending = false;
            Actor->RunGeneration();
            return false;
        }), 0.10f);
        return;
    }
#endif

    RunGeneration();
}

void AMedievalVillageActor::RunGeneration()
{
    if (!PCG || !ConfigurePCG())
    {
        UE_LOG(LogMedievalVillage, Warning, TEXT("Cannot generate village: PCG graph is not assigned or not found (%s). Run Village.CreateAssets in the editor."), *GraphAsset.ToString());
        return;
    }

    if (PCG->IsGenerating())
    {
        return;
    }

    PCG->bActivated = true;
    PCG->GenerateLocal(true);
}

void AMedievalVillageActor::GenerateVillage()
{
    Modify();
    bGenerationEnabled = true;
    if (IsEditorWorld(GetWorld()))
    {
        RequestGeneration(true);
    }
    else
    {
        RunGeneration();
    }
}

void AMedievalVillageActor::ClearVillage()
{
    Modify();
    bGenerationEnabled = false;
    if (PCG)
    {
        if (PCG->IsGenerating())
        {
            PCG->CancelGeneration();
        }
        PCG->CleanupLocal(true);
    }
}

void AMedievalVillageActor::RegenerateVillage(int32 NewSeed)
{
    Modify();
    Seed = NewSeed;
    GenerateVillage();
}

bool AMedievalVillageActor::IsVillageGenerating() const
{
    return PCG && PCG->IsGenerating();
}
