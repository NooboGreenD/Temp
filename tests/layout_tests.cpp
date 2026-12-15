#include "MedievalVillageLayout.h"
#include "MedievalVillageGeometry.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>
#include <string>
#include <set>
#include <vector>

namespace L = MedievalVillage::Layout;
namespace G = MedievalVillage::Geometry;

namespace
{
    int Failures = 0;
    int Assertions = 0;

    void Expect(bool Condition, const char* Message)
    {
        ++Assertions;
        if (!Condition)
        {
            ++Failures;
            std::cerr << "FAIL: " << Message << '\n';
        }
    }

    bool Close(float A, float B, float Tolerance = 0.0001f)
    {
        return std::abs(A - B) <= Tolerance;
    }

    bool Same(const L::FVector3& A, const L::FVector3& B)
    {
        return Close(A.X, B.X) && Close(A.Y, B.Y) && Close(A.Z, B.Z);
    }

    bool Same(const L::FItem& A, const L::FItem& B)
    {
        return A.Role == B.Role && Same(A.Location, B.Location) && Same(A.Scale, B.Scale) &&
            Close(A.Pitch, B.Pitch) && Close(A.Yaw, B.Yaw) && Close(A.Roll, B.Roll) &&
            A.Seed == B.Seed && A.District == B.District && A.HouseIndex == B.HouseIndex && Same(A.HouseAnchor, B.HouseAnchor) &&
            A.HouseVariant == B.HouseVariant && A.DistrictType == B.DistrictType && A.bSplineGenerated == B.bSplineGenerated &&
            Same(A.TerrainNormal, B.TerrainNormal) && Close(A.SplineOffset, B.SplineOffset) && A.bHasSegment == B.bHasSegment &&
            Same(A.SegmentA, B.SegmentA) && Same(A.SegmentB, B.SegmentB) && Close(A.SegmentWidth, B.SegmentWidth) &&
            Close(A.SegmentHeight, B.SegmentHeight) && A.bTerrainProjected == B.bTerrainProjected && A.bWallModule == B.bWallModule && A.Architecture == B.Architecture && A.bYardDressing == B.bYardDressing && A.bDressingFromSpline == B.bDressingFromSpline && A.bDressingFromPlaza == B.bDressingFromPlaza && Same(A.DressingAnchor, B.DressingAnchor);
    }

    bool Same(const std::vector<L::FItem>& A, const std::vector<L::FItem>& B)
    {
        return A.size() == B.size() && std::equal(A.begin(), A.end(), B.begin(), [](const L::FItem& X, const L::FItem& Y) { return Same(X, Y); });
    }

    std::vector<L::FItem> Build(L::FSettings S)
    {
        std::vector<L::FItem> Items;
        L::Build(S, [&Items](const L::FItem& Item) { Items.push_back(Item); });
        return Items;
    }

    int Count(const std::vector<L::FItem>& Items, L::ERole Role)
    {
        return static_cast<int>(std::count_if(Items.begin(), Items.end(), [Role](const L::FItem& Item) { return Item.Role == Role; }));
    }

    int Houses(const std::vector<L::FItem>& Items)
    {
        return Count(Items, L::ERole::House) + Count(Items, L::ERole::Wall);
    }

    float FootprintGap(const L::FItem& A, const L::FItem& B)
    {
        const L::FVector3 AU = L::Polar(1.0f, A.Yaw), AV{-AU.Y, AU.X, 0.0f};
        const L::FVector3 BU = L::Polar(1.0f, B.Yaw), BV{-BU.Y, BU.X, 0.0f};
        const float AX = L::HouseFront(A) * 0.5f, AY = L::HouseSide(A) * 0.5f;
        const float BX = L::HouseFront(B) * 0.5f, BY = L::HouseSide(B) * 0.5f;
        const auto Dot = [](const L::FVector3& X, const L::FVector3& Y) { return X.X * Y.X + X.Y * Y.Y; };
        float Gap = -std::numeric_limits<float>::max();
        for (const L::FVector3& Axis : {AU, AV, BU, BV})
        {
            const float RA = AX * std::abs(Dot(AU, Axis)) + AY * std::abs(Dot(AV, Axis));
            const float RB = BX * std::abs(Dot(BU, Axis)) + BY * std::abs(Dot(BV, Axis));
            Gap = std::max(Gap, std::abs(Dot(L::Subtract(B.HouseAnchor, A.HouseAnchor), Axis)) - RA - RB);
        }
        return Gap;
    }

    int HouseOverlaps(const std::vector<L::FItem>& Items)
    {
        std::vector<L::FItem> Primaries;
        for (const L::FItem& Item : Items) if (L::IsPrimaryHouse(Item.Role) && Item.HouseIndex >= 0) Primaries.push_back(Item);
        int Overlaps = 0;
        for (std::size_t A = 0; A < Primaries.size(); ++A) for (std::size_t B = A + 1; B < Primaries.size(); ++B)
        {
            const L::FItem& X = Primaries[A]; const L::FItem& Y = Primaries[B];
            const float DX = X.HouseAnchor.X - Y.HouseAnchor.X, DY = X.HouseAnchor.Y - Y.HouseAnchor.Y;
            const float Radius = (std::hypot(L::HouseFront(X), L::HouseSide(X)) + std::hypot(L::HouseFront(Y), L::HouseSide(Y))) * 0.5f;
            if (DX * DX + DY * DY <= Radius * Radius && FootprintGap(X, Y) < -0.01f) ++Overlaps;
        }
        return Overlaps;
    }

    bool AllFinite(const std::vector<L::FItem>& Items)
    {
        for (const L::FItem& Item : Items)
        {
            const float Values[] = {Item.Location.X, Item.Location.Y, Item.Location.Z, Item.Scale.X, Item.Scale.Y, Item.Scale.Z, Item.Pitch, Item.Yaw, Item.Roll};
            for (const float Value : Values)
            {
                if (!std::isfinite(Value)) return false;
            }
            if (Item.Scale.X <= 0.0f || Item.Scale.Y <= 0.0f || Item.Scale.Z <= 0.0f || Item.Seed < 0) return false;
        }
        return true;
    }

    struct FFormatCase
    {
        L::EFormat Format;
        const char* Name;
        int Houses;
        int Districts;
        int Floors;
    };

    const FFormatCase Formats[] = {
        {L::EFormat::VillageRing, "VillageRing", 36, 0, 1},
        {L::EFormat::VillageStation, "VillageStation", 24, 0, 1},
        {L::EFormat::VillageClearing, "VillageClearing", 22, 0, 1},
        {L::EFormat::VillageRiver, "VillageRiver", 28, 0, 1},
        {L::EFormat::VillageMarsh, "VillageMarsh", 32, 0, 1},
        {L::EFormat::VillageHill, "VillageHill", 20, 0, 1},
        {L::EFormat::TownGrid, "TownGrid", 112, 2, 2},
        {L::EFormat::TownFort, "TownFort", 80, 2, 2},
        {L::EFormat::TownMarket, "TownMarket", 80, 2, 2},
        {L::EFormat::TownIndustrial, "TownIndustrial", 80, 2, 2},
        {L::EFormat::CityGrid, "CityGrid", 160, 4, 3},
        {L::EFormat::CityRadial, "CityRadial", 104, 8, 3},
        {L::EFormat::CityConcentric, "CityConcentric", 140, 3, 3},
        {L::EFormat::CityCanal, "CityCanal", 64, 4, 3},
        {L::EFormat::CityIslands, "CityIslands", 96, 4, 3},
        {L::EFormat::CityTerraces, "CityTerraces", 96, 3, 3},
        {L::EFormat::CityTwoShores, "CityTwoShores", 58, 2, 3},
        {L::EFormat::CityGlacier, "CityGlacier", 56, 3, 3},
        {L::EFormat::CityCapital, "CityCapital", 104, 8, 3},
        {L::EFormat::CityHarbor, "CityHarbor", 64, 3, 3},
        {L::EFormat::CityShrineRing, "CityShrineRing", 48, 4, 3},
        {L::EFormat::TownDunes, "TownDunes", 40, 0, 2},
        {L::EFormat::TownMushroom, "TownMushroom", 48, 0, 2},
        {L::EFormat::TownKapishcheRing, "TownKapishcheRing", 48, 0, 2},
        {L::EFormat::TownKapishcheCamps, "TownKapishcheCamps", 24, 3, 2},
        {L::EFormat::TownDunesCaravan, "TownDunesCaravan", 48, 0, 2},
        {L::EFormat::TownLowlandsBoiling, "TownLowlandsBoiling", 48, 0, 2},
        {L::EFormat::TownBaronyCastle, "TownBaronyCastle", 32, 2, 2},
        {L::EFormat::TownBaronyCove, "TownBaronyCove", 24, 0, 2},
        {L::EFormat::TownSteppeRing, "TownSteppeRing", 112, 8, 2},
        {L::EFormat::VillageSteppeFort, "VillageSteppeFort", 32, 0, 1},
        {L::EFormat::VillageMarshPump, "VillageMarshPump", 32, 0, 1},
        {L::EFormat::CityOkoCathedral, "CityOkoCathedral", 80, 4, 3},
        {L::EFormat::CityCrossingDyuker, "CityCrossingDyuker", 96, 2, 3},
        {L::EFormat::TownCrossingFerry, "TownCrossingFerry", 56, 5, 2},
        {L::EFormat::CityCapitalVertical, "CityCapitalVertical", 96, 4, 3},
        {L::EFormat::TownGovernorate, "TownGovernorate", 48, 2, 2},
        {L::EFormat::CityGovernorateFactory, "CityGovernorateFactory", 112, 4, 3},
        {L::EFormat::VillageSteppeMill, "VillageSteppeMill", 20, 0, 1},
        {L::EFormat::CityWaltConcentric, "CityWaltConcentric", 1200, 3, 3},
        {L::EFormat::CityPristanFan, "CityPristanFan", 1020, 3, 3}
    };

    void TestFormats()
    {
        Expect(sizeof(Formats) / sizeof(Formats[0]) == static_cast<std::size_t>(L::EFormat::Count), "41 formats");
        for (std::size_t Index = 0; Index < sizeof(Formats) / sizeof(Formats[0]); ++Index)
        {
            const FFormatCase& Test = Formats[Index];
            const std::string Label = Test.Name;
            Expect(static_cast<int>(Test.Format) == static_cast<int>(Index), (Label + ": stable index").c_str());
            L::FSettings S;
            S.Format = Test.Format;
            const L::FSettings Safe = L::Sanitize(S);
            Expect(Safe.HouseCount == Test.Houses, (Label + ": default houses").c_str());
            Expect(Safe.DistrictCount == Test.Districts, (Label + ": default districts").c_str());
            Expect(L::FloorsFor(Safe) == Test.Floors, (Label + ": floors").c_str());
            const bool bWide = Test.Format == L::EFormat::VillageHill || Test.Format == L::EFormat::VillageSteppeMill || Test.Format == L::EFormat::VillageMarsh;
            const bool bSteppe = Test.Format == L::EFormat::TownSteppeRing;
            Expect(Close(Safe.Radius, L::IsVillage(Test.Format) ? (bWide ? 16200.0f : 8100.0f) : (bSteppe ? 24000.0f : (L::IsTown(Test.Format) ? 14400.0f : (L::IsLargeCityFormat(Test.Format) ? 337500.0f : (L::IsCapital(Test.Format) ? 29250.0f : 22500.0f))))), (Label + ": radius").c_str());
            const std::vector<L::FItem> Items = Build(S);
            Expect(!Items.empty(), (Label + ": non-empty").c_str());
            Expect(Houses(Items) == Test.Houses, (Label + ": emitted house count").c_str());
            Expect(AllFinite(Items), (Label + ": finite output and positive scale").c_str());
            Expect(HouseOverlaps(Items) == 0, (Label + ": default house footprints do not overlap").c_str());
            Expect(Same(Items, Build(S)), (Label + ": deterministic").c_str());
        }
    }

    void TestDefaultRing()
    {
        const L::FSettings S;
        const std::vector<L::FItem> Items = Build(S);
        Expect(Houses(Items) == 36, "default ring has thirty-six houses");
        Expect(Count(Items, L::ERole::Ground) == 1, "default ground");
        Expect(Count(Items, L::ERole::Road) == 2, "default cross roads");
        Expect(Count(Items, L::ERole::Plaza) == 1, "default plaza");
        Expect(Count(Items, L::ERole::Roof) == 72, "default two roof parts per house");
        Expect(Count(Items, L::ERole::Door) == 37, "default house and tower doors");
        Expect(Count(Items, L::ERole::Window) == 217, "default front, side, back, gable and tower windows");
        Expect(Count(Items, L::ERole::WellBase) == 1, "default well base");
        Expect(Count(Items, L::ERole::TowerWall) == 1, "default tower wall");
        Expect(Count(Items, L::ERole::Trunk) == 24, "default twenty-four trees");
        Expect(Count(Items, L::ERole::Canopy) == 48, "default two canopy instances per tree");
        Expect(Count(Items, L::ERole::Crate) == 36 && Count(Items, L::ERole::Barrel) == 36, "default props");
        Expect(Count(Items, L::ERole::Vein) == 1, "default vein marker");
        for (const L::FItem& Item : Items)
        {
            if (Item.Role == L::ERole::Wall)
            {
                const float Radius = std::sqrt(Item.Location.X * Item.Location.X + Item.Location.Y * Item.Location.Y);
                Expect((Radius > 7900.0f && Radius < 8800.0f) || (Radius > 12400.0f && Radius < 13200.0f), "houses are on the ring");
            }
        }
    }

    void TestSeedAndScales()
    {
        L::FSettings S;
        const std::vector<L::FItem> A = Build(S);
        S.Seed = 1338;
        const std::vector<L::FItem> B = Build(S);
        Expect(A.size() == B.size(), "seed does not change item count");
        Expect(!Same(A, B), "different seed changes output");
        bool bSeedChanged = false;
        bool bPositionChanged = false;
        for (std::size_t Index = 0; Index < A.size(); ++Index)
        {
            bSeedChanged |= A[Index].Seed != B[Index].Seed;
            bPositionChanged |= !Same(A[Index].Location, B[Index].Location);
        }
        Expect(bSeedChanged && bPositionChanged, "different seed changes point seeds and jitter");
        Expect(L::PointSeed(-1, 12) >= 0, "negative seed maps to nonnegative point seed");
        S.Seed = 1337;
        S.HouseCount = 8;
        S.HouseScale = 2.0f;
        const std::vector<L::FItem> Large = Build(S);
        const auto WallA = std::find_if(A.begin(), A.end(), [](const L::FItem& Item) { return Item.Role == L::ERole::Wall; });
        const auto WallB = std::find_if(Large.begin(), Large.end(), [](const L::FItem& Item) { return Item.Role == L::ERole::Wall; });
        Expect(WallA != A.end() && WallB != Large.end() && WallB->Scale.X > WallA->Scale.X, "house scale changes geometry");
    }

    void TestFeaturesAndWholeMeshes()
    {
        L::FSettings S;
        S.bGround = S.bRoads = S.bTower = S.bWell = S.bTrees = S.bFences = S.bProps = S.bDetails = S.bVeins = false;
        const std::vector<L::FItem> Minimal = Build(S);
        Expect(Houses(Minimal) == 36, "features off retain houses");
        Expect(Count(Minimal, L::ERole::Roof) == 72, "features off retain house roofs");
        Expect(Count(Minimal, L::ERole::Ground) == 0 && Count(Minimal, L::ERole::Road) == 0 && Count(Minimal, L::ERole::TowerWall) == 0 && Count(Minimal, L::ERole::WellBase) == 0 && Count(Minimal, L::ERole::Trunk) == 0 && Count(Minimal, L::ERole::Fence) == 0 && Count(Minimal, L::ERole::FenceRail) == 0 && Count(Minimal, L::ERole::Crate) == 0 && Count(Minimal, L::ERole::Vein) == 0, "feature switches suppress respective roles");
        Expect(Count(Minimal, L::ERole::Door) == 0 && Count(Minimal, L::ERole::Window) == 0, "details suppress door and windows");

        S = {};
        S.bHouseWhole = S.bTowerWhole = S.bWellWhole = S.bTreeWhole = S.bFenceWhole = true;
        const std::vector<L::FItem> Whole = Build(S);
        Expect(Count(Whole, L::ERole::House) == 36 && Count(Whole, L::ERole::Wall) == 0 && Count(Whole, L::ERole::Roof) == 0, "whole house replaces component parts");
        Expect(Count(Whole, L::ERole::Tower) == 1 && Count(Whole, L::ERole::TowerWall) == 0 && Count(Whole, L::ERole::TowerRoof) == 0, "whole tower replaces component parts");
        Expect(Count(Whole, L::ERole::Well) == 1 && Count(Whole, L::ERole::WellBase) == 0, "whole well replaces component parts");
        Expect(Count(Whole, L::ERole::Tree) == 24 && Count(Whole, L::ERole::Trunk) == 0 && Count(Whole, L::ERole::Canopy) == 0, "whole tree replaces component parts");
        Expect(Count(Whole, L::ERole::FencePost) == 0, "whole fence replaces posts");
        Expect(Count(Whole, L::ERole::FenceRail) == 4, "whole fence does not replace the separate Vein rails");
    }

    void TestInfrastructure()
    {
        L::FSettings S;
        S.Format = L::EFormat::CityCanal;
        std::vector<L::FItem> Items = Build(S);
        Expect(Count(Items, L::ERole::Water) > 0 && Count(Items, L::ERole::CanalBank) > 0 && Count(Items, L::ERole::Bridge) > 0, "canal infrastructure");
        S.bWater = false;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Water) == 0 && Count(Items, L::ERole::CanalBank) == 0 && Count(Items, L::ERole::Bridge) == 0, "water switch also suppresses water infrastructure");
        S = {};
        S.Format = L::EFormat::TownIndustrial;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Rail) == 2 && Count(Items, L::ERole::Industrial) == 3, "industrial rail and buildings");
        S.bRail = false;
        S.bCityLandmarks = false;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Rail) == 0 && Count(Items, L::ERole::Industrial) == 0, "rail and landmark switches");
        S = {};
        S.Format = L::EFormat::CityShrineRing;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Chapel) == 16, "sixteen chapels");
        S = {};
        S.Format = L::EFormat::CityHarbor;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Dock) == 3, "harbor docks");
        S = {};
        S.Format = L::EFormat::CityTerraces;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Terrace) == 3, "terrace platforms");
        Expect(std::any_of(Items.begin(), Items.end(), [](const L::FItem& Item) { return Item.Role == L::ERole::Wall && Item.Location.Z > 180.0f; }), "terrace house height differs");
    }

    void TestFloorsAndDistricts()
    {
        L::FSettings S;
        S.Format = L::EFormat::CityGrid;
        S.CityFloors = 1;
        const std::vector<L::FItem> One = Build(S);
        S.CityFloors = 5;
        const std::vector<L::FItem> Five = Build(S);
        Expect(Count(Five, L::ERole::Window) > Count(One, L::ERole::Window), "city floors add windows");
        const auto W1 = std::find_if(One.begin(), One.end(), [](const L::FItem& Item) { return Item.Role == L::ERole::Wall; });
        const auto W5 = std::find_if(Five.begin(), Five.end(), [](const L::FItem& Item) { return Item.Role == L::ERole::Wall; });
        Expect(W1 != One.end() && W5 != Five.end() && W5->Scale.Z > W1->Scale.Z, "city floors add height");
        S.DistrictCount = 4;
        const std::vector<L::FItem> Districts = Build(S);
        Expect(Count(Districts, L::ERole::DistrictPlaza) == 4, "district plazas");
        bool bSawDistrict = false;
        for (const L::FItem& Item : Districts)
        {
            Expect(Item.District >= 0 && Item.District < 4, "district IDs are in bounds");
            bSawDistrict |= Item.District != 0;
        }
        Expect(bSawDistrict, "nonzero district IDs appear");
        S.Format = L::EFormat::VillageRing;
        S.DistrictCount = 8;
        const std::vector<L::FItem> Village = Build(S);
        Expect(std::all_of(Village.begin(), Village.end(), [](const L::FItem& Item) { return Item.District == 0; }), "village ring has a single district");
    }

    bool Has(const std::vector<L::FItem>& Items, L::ERole Role, int Minimum = 1)
    {
        return Count(Items, Role) >= Minimum;
    }

    bool HousesMoved(const std::vector<L::FItem>& A, const std::vector<L::FItem>& B)
    {
        std::vector<L::FVector3> X, Y;
        for (const L::FItem& Item : A) if (Item.Role == L::ERole::Wall || Item.Role == L::ERole::House) X.push_back(Item.Location);
        for (const L::FItem& Item : B) if (Item.Role == L::ERole::Wall || Item.Role == L::ERole::House) Y.push_back(Item.Location);
        if (X.size() != Y.size()) return true;
        for (std::size_t Index = 0; Index < X.size(); ++Index) if (!Same(X[Index], Y[Index])) return true;
        return false;
    }

    void TestCanonicalInfrastructure()
    {
        L::FSettings S;
        S.Format = L::EFormat::VillageStation;
        auto Items = Build(S);
        Expect(Has(Items, L::ERole::Station) && Has(Items, L::ERole::Platform) && Has(Items, L::ERole::Kiln) && Has(Items, L::ERole::Chapel), "station village has station, platform, kiln and chapel");
        S.Format = L::EFormat::VillageClearing; Items = Build(S);
        Expect(Count(Items, L::ERole::CityGate) == 2 && Count(Items, L::ERole::Kiln) == 2 && Has(Items, L::ERole::WellBase), "clearing has two gates, kilns and a well");
        S.Format = L::EFormat::VillageRiver; Items = Build(S);
        Expect(Has(Items, L::ERole::Crane) && Has(Items, L::ERole::Ferry) && Has(Items, L::ERole::Rail) && Has(Items, L::ERole::Bridge), "river settlement has crane, tug, rail and bridge");
        S.Format = L::EFormat::VillageMarsh; Items = Build(S);
        Expect(Count(Items, L::ERole::Stilt) == 4 * L::DefaultHouses(S.Format), "marsh houses are supported by four stilts each");
        Expect(Has(Items, L::ERole::Boardwalk, 2) && Has(Items, L::ERole::Island) && Has(Items, L::ERole::Kiln) && Has(Items, L::ERole::Crane), "marsh boardwalks, peat island, kilns and pumps");
        Expect(std::any_of(Items.begin(), Items.end(), [](const L::FItem& Item) { return Item.Role == L::ERole::Vein && Item.Location.X < 0.0f && Item.Location.Y < 0.0f; }) && Has(Items, L::ERole::VeinRoot), "marsh collapse and roots are southwest");
        S.bHouseWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Stilt) == 4 * L::DefaultHouses(S.Format), "whole marsh houses keep structural stilts");
        S = {}; S.Format = L::EFormat::TownDunes; Items = Build(S);
        Expect(Has(Items, L::ERole::Mine) && Has(Items, L::ERole::Crane, 2) && Has(Items, L::ERole::Boardwalk) && Has(Items, L::ERole::Mast), "dunes mine, cranes, gallery and siren");
        S.Format = L::EFormat::TownMushroom; Items = Build(S);
        Expect(Has(Items, L::ERole::Hospital) && Has(Items, L::ERole::Mushroom) && Has(Items, L::ERole::Field), "echo village has hospital, mushroom and gardens");
        S.Format = L::EFormat::TownKapishcheRing; Items = Build(S);
        Expect(Has(Items, L::ERole::Lake) && Has(Items, L::ERole::Island) && Has(Items, L::ERole::Spire) && Has(Items, L::ERole::Bridge) && Has(Items, L::ERole::Chapel, 8), "kapishche ring has lake, island, spire, causeway and lights");
        bool bSpireTall = false; for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Spire) bSpireTall |= Item.Scale.Z >= 149.0f;
        Expect(bSpireTall, "kapishche spire is 150 m");
        S.Format = L::EFormat::TownKapishcheCamps; Items = Build(S);
        Expect(Has(Items, L::ERole::Spire) && Has(Items, L::ERole::CityWall) && Has(Items, L::ERole::FenceRail) && Has(Items, L::ERole::Rail), "three camps include spire, fort, palisade and rail");
        S.Format = L::EFormat::TownDunesCaravan; Items = Build(S);
        Expect(Has(Items, L::ERole::CityWall) && Count(Items, L::ERole::WellBase) == 1 && Count(Items, L::ERole::Cistern) == 1 && Has(Items, L::ERole::Field) && Has(Items, L::ERole::MarketStall), "caravanserai has courtyard wall, well, cistern, fields and trade");
        S.bWellWhole = true; Items = Build(S); Expect(Count(Items, L::ERole::Well) == 1 && Count(Items, L::ERole::WellBase) == 0 && Count(Items, L::ERole::Cistern) == 1, "caravanserai whole well replaces its fallback but keeps cistern"); S.bWellWhole = false;
        S.Format = L::EFormat::TownLowlandsBoiling; Items = Build(S);
        Expect(Count(Items, L::ERole::Kiln) == 6 && Has(Items, L::ERole::Station) && Has(Items, L::ERole::VeinRoot), "boiling works has six kilns, station and advancing roots");
        S.Format = L::EFormat::TownBaronyCastle; Items = Build(S);
        Expect(Has(Items, L::ERole::CityWall) && Has(Items, L::ERole::FenceRail) && Has(Items, L::ERole::Mill) && Has(Items, L::ERole::Chapel) && Has(Items, L::ERole::MarketStall), "barony posad has keep, palisade, mill, chapel and market");
        S.Format = L::EFormat::TownBaronyCove; Items = Build(S);
        Expect(Has(Items, L::ERole::Water) && Has(Items, L::ERole::Dock, 3) && Has(Items, L::ERole::Industrial) && Has(Items, L::ERole::Ferry) && Has(Items, L::ERole::Mast), "pirate cove has water, docks, shipyard, ferry and beacon");
        S.Format = L::EFormat::TownSteppeRing; Items = Build(S);
        Expect(Count(Items, L::ERole::CityGate) == 4 && Has(Items, L::ERole::Mill) && Has(Items, L::ERole::Station) && Has(Items, L::ERole::Mast, 3) && Has(Items, L::ERole::MarketStall), "steppe ring has four gates, mill, station, masts and market");
        Expect(L::SteppeRings(32) == 4 && L::SteppeRings(48) == 5 && L::SteppeRings(72) == 7 && L::SteppeRings(1) == 1, "steppe rings step down for smaller counts and clamp");
        S.Format = L::EFormat::VillageSteppeFort; Items = Build(S);
        Expect(Has(Items, L::ERole::Station) && Has(Items, L::ERole::Platform) && Has(Items, L::ERole::CityWall) && Count(Items, L::ERole::Rail) == 4 && Has(Items, L::ERole::WellBase), "fortress station has two tracks, platform, walls and well");
        S.Format = L::EFormat::VillageMarshPump; Items = Build(S);
        Expect(Has(Items, L::ERole::Kiln) && Has(Items, L::ERole::Crane, 3) && Has(Items, L::ERole::Field, 6) && Has(Items, L::ERole::Station) && Has(Items, L::ERole::VeinRoot), "pump station has pump, cranes, fields, station and sinkhole roots");
        S.Format = L::EFormat::CityOkoCathedral; Items = Build(S);
        Expect(Has(Items, L::ERole::Lake) && Has(Items, L::ERole::Island, 5) && Has(Items, L::ERole::Bridge, 4) && Has(Items, L::ERole::Spire) && Has(Items, L::ERole::Station) && Has(Items, L::ERole::MarketStall) && Has(Items, L::ERole::Oko) && Count(Items, L::ERole::Ferry) == 0, "cathedral islands have lake, islands, bridges, spire, station, shore market and dark Oko but no vessels");
        Expect(std::all_of(Items.begin(), Items.end(), [](const L::FItem& Item) { return Item.Role != L::ERole::Wall || (Item.Location.Y < 0.0f && std::sqrt(Item.Location.X * Item.Location.X + Item.Location.Y * Item.Location.Y) > 4000.0f); }), "cathedral housing is on the shore, not on the four ritual islands");
        S.Format = L::EFormat::CityCrossingDyuker; Items = Build(S);
        Expect(Has(Items, L::ERole::Station) && Has(Items, L::ERole::CityWall) && Count(Items, L::ERole::Rail) == 4 && Has(Items, L::ERole::Bridge, 5) && Has(Items, L::ERole::VeinRoot, 2) && Has(Items, L::ERole::Ferry), "dyuker has station, walls, two tracks, caissons, two roots and ferry");
        S.Format = L::EFormat::TownCrossingFerry; Items = Build(S);
        Expect(Count(Items, L::ERole::Island) == 5 && Count(Items, L::ERole::Station) == 5 && Count(Items, L::ERole::Ferry) == 4 && Count(Items, L::ERole::Mast) == 5, "ferry chain has five islands, stations and masts and four ferries");
        for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Wall)
        {
            // Past twenty houses the chain moves to the alternating shore
            // bands; both districts keep the ferry houses off the channel.
            const float X = std::abs(Item.Location.X), Y = std::abs(Item.Location.Y);
            Expect(Item.District == 2 && ((Y < 3000.0f && X < 0.40f * L::Sanitize(S).Radius) || (Y >= 4000.0f && Y <= 16000.0f && X <= 19000.0f)), "ferry housing stays on the island or in the shore bands");
        }
        S.Format = L::EFormat::CityCapitalVertical; Items = Build(S);
        Expect(Has(Items, L::ERole::Spire) && Has(Items, L::ERole::Terrace, 4) && Has(Items, L::ERole::Boardwalk, 3) && Has(Items, L::ERole::Station) && Has(Items, L::ERole::Rail), "vertical capital has spire, four tiers, boardwalks, station and rail");
        bool bUpper = false; for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Wall) bUpper |= Item.Location.Z > 500.0f;
        Expect(bUpper, "vertical capital housing is elevated");
        S.Format = L::EFormat::TownGovernorate; Items = Build(S);
        Expect(Has(Items, L::ERole::Civic) && Has(Items, L::ERole::Chapel) && Has(Items, L::ERole::Station) && Has(Items, L::ERole::CityWall) && Has(Items, L::ERole::VeinRoot), "governorate has civic hall, chapel, station, walls and old corner");
        S.Format = L::EFormat::CityGovernorateFactory; Items = Build(S);
        Expect(Has(Items, L::ERole::Industrial) && Count(Items, L::ERole::Kiln) == 2 && Has(Items, L::ERole::Mine) && Has(Items, L::ERole::Rail, 4) && Has(Items, L::ERole::VeinRoot), "factory town has industrial hall, kilns, mine, rail loop and roots");
        S.Format = L::EFormat::VillageSteppeMill; Items = Build(S);
        Expect(Has(Items, L::ERole::Mill) && Has(Items, L::ERole::Field, 6) && Has(Items, L::ERole::WellBase) && Has(Items, L::ERole::Mast), "steppe mill hamlet has mill, fields, well and signal mast");
        bool bMillTall = false; for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Mill) bMillTall |= Item.Scale.Z >= 59.0f;
        Expect(bMillTall, "steppe mill is 60 m");
        S.Format = L::EFormat::VillageHill; Items = Build(S);
        Expect(Has(Items, L::ERole::Landmark) && !Has(Items, L::ERole::Mill), "old hill hamlet remains distinct from canonical steppe mill");
    }

    void TestCanonicalSwitchesAndWholeMeshes()
    {
        for (const FFormatCase& Test : Formats)
        {
            L::FSettings S; S.Format = Test.Format;
            const std::vector<L::FItem> Full = Build(S);
            S.bWater = false; const std::vector<L::FItem> Dry = Build(S);
            Expect(Count(Dry, L::ERole::Water) == 0 && Count(Dry, L::ERole::Lake) == 0 && Count(Dry, L::ERole::Bridge) == 0 && Count(Dry, L::ERole::Dock) == 0 && Count(Dry, L::ERole::Ferry) == 0 && Count(Dry, L::ERole::Ice) == 0 && Count(Dry, L::ERole::Oko) == 0, (std::string(Test.Name) + ": water switch removes all water infrastructure").c_str());
            S = {}; S.Format = Test.Format; S.bRail = false; const std::vector<L::FItem> NoRail = Build(S);
            Expect(Count(NoRail, L::ERole::Rail) == 0 && Count(NoRail, L::ERole::RailSleeper) == 0, (std::string(Test.Name) + ": rail switch removes rails and sleepers").c_str());
            S = {}; S.Format = Test.Format; S.bCityLandmarks = false; const std::vector<L::FItem> NoLandmarks = Build(S);
            Expect(Count(NoLandmarks, L::ERole::Station) == 0 && Count(NoLandmarks, L::ERole::Crane) == 0 && Count(NoLandmarks, L::ERole::Kiln) == 0 && Count(NoLandmarks, L::ERole::Spire) == 0 && Count(NoLandmarks, L::ERole::Mill) == 0 && Count(NoLandmarks, L::ERole::Mine) == 0 && Count(NoLandmarks, L::ERole::Hospital) == 0 && Count(NoLandmarks, L::ERole::FireRedoubt) == 0, (std::string(Test.Name) + ": landmark switch suppresses specialized landmarks").c_str());
            S = {}; S.Format = Test.Format; S.bVeins = false; const std::vector<L::FItem> NoVeins = Build(S);
            Expect(Count(NoVeins, L::ERole::Vein) == 0 && Count(NoVeins, L::ERole::VeinRoot) == 0, (std::string(Test.Name) + ": vein switch suppresses roots and marker").c_str());
            S = {}; S.Format = Test.Format; S.bDetails = false; const std::vector<L::FItem> NoDetails = Build(S);
            Expect(Count(NoDetails, L::ERole::Door) == 0 && Count(NoDetails, L::ERole::Window) == 0 && Count(NoDetails, L::ERole::VeinRoot) == 0, (std::string(Test.Name) + ": details switch suppresses doors, windows and roots").c_str());
            S = {}; S.Format = Test.Format; S.bHouseWhole = true; const std::vector<L::FItem> Whole = Build(S);
            Expect(Houses(Whole) == L::DefaultHouses(Test.Format) && Count(Whole, L::ERole::Wall) == 0 && Count(Whole, L::ERole::Roof) == 0 && AllFinite(Whole), (std::string(Test.Name) + ": whole houses retain count and finite geometry").c_str());
            Expect(!Full.empty(), (std::string(Test.Name) + ": full output is nonempty").c_str());
        }
        L::FSettings S; S.Format = L::EFormat::VillageStation; S.bMastWhole = true;
        auto Items = Build(S);
        Expect(Count(Items, L::ERole::Mast) == 1 && Count(Items, L::ERole::MetalCore) == 1, "a standalone mast mesh does not replace the kiln chimney");
        S.bStationWhole = true; S.bKilnWhole = true;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Station) == 1 && Count(Items, L::ERole::Kiln) == 1 && Count(Items, L::ERole::MetalCore) == 0, "whole station and kiln are emitted once and suppress fallback details");
        for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Station || Item.Role == L::ERole::Kiln) Expect(Same(Item.Scale, {1.0f, 1.0f, 1.0f}), "whole infrastructure uses ground pivot and unit scale");
        S = {}; S.Format = L::EFormat::CityHarbor; S.bCraneWhole = true; S.bFireRedoubtWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Crane) == 2 && Count(Items, L::ERole::FireRedoubt) == 2, "whole harbor cranes and fire redoubts");
        S = {}; S.Format = L::EFormat::TownKapishcheRing; S.bSpireWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Mast) == 1 && Count(Items, L::ERole::MetalCore) == 0, "the independent station mast remains when only the spire is whole");
        S.bStationWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Spire) == 1 && Count(Items, L::ERole::Mast) == 0, "whole spire suppresses its fallback details");
        S = {}; S.Format = L::EFormat::CityCapital; S.bLandmarkWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Landmark) == 1 && Count(Items, L::ERole::Spire) == 0, "legacy whole landmark remains supported in Valt A/B");
        S.bSpireWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Spire) == 1 && Count(Items, L::ERole::Landmark) == 0 && Count(Items, L::ERole::Civic) == 1, "specific whole spire takes precedence without removing Valt civic building");
        S = {}; S.Format = L::EFormat::CityCapitalVertical; S.bSpireWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Spire) == 1 && Count(Items, L::ERole::Landmark) == 0, "vertical capital does not duplicate its dedicated spire");
        S = {}; S.Format = L::EFormat::TownDunes; S.bMineWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Mine) == 1, "whole mine is emitted once");
        S = {}; S.Format = L::EFormat::TownMushroom; S.bHospitalWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Hospital) == 1, "whole hospital is emitted once");
    }

    void TestJitterRolesAndDenseFormats()
    {
        for (const FFormatCase& Test : Formats)
        {
            L::FSettings S; S.Format = Test.Format; S.LayoutJitter = 0.0f;
            const std::vector<L::FItem> Exact = Build(S);
            S.LayoutJitter = 1.0f; const std::vector<L::FItem> Jitter = Build(S);
            Expect(HousesMoved(Exact, Jitter), (std::string(Test.Name) + ": jitter changes house positions").c_str());
            S.Seed = 1338; const std::vector<L::FItem> Other = Build(S);
            Expect(HousesMoved(Jitter, Other), (std::string(Test.Name) + ": seed changes house positions").c_str());
            Expect(Same(Other, Build(S)), (std::string(Test.Name) + ": seed remains deterministic").c_str());
            S.Seed = 1337; S.HouseCount = 160; S.TreeCount = 100; S.Radius = 1000.0f; S.HouseScale = 2.0f; S.DistrictCount = 8;
            const std::vector<L::FItem> Dense = Build(S);
            Expect(Houses(Dense) == 160 && AllFinite(Dense), (std::string(Test.Name) + ": dense finite output").c_str());
            S.HouseCount = 0; S.TreeCount = 0; const std::vector<L::FItem> Empty = Build(S);
            Expect(Houses(Empty) == 0 && AllFinite(Empty), (std::string(Test.Name) + ": zero houses remains finite").c_str());
            S.HouseCount = 1; const std::vector<L::FItem> Single = Build(S);
            Expect(Houses(Single) == 1 && AllFinite(Single), (std::string(Test.Name) + ": single house remains finite").c_str());
        }
        for (int Index = 0; Index < static_cast<int>(L::ERole::Count); ++Index)
        {
            const L::ERole Role = static_cast<L::ERole>(Index);
            const std::string Name = L::RoleName(Role);
            Expect(!Name.empty() && Name != "Unknown", "every role has a name");
            for (int Other = 0; Other < Index; ++Other) Expect(Name != L::RoleName(static_cast<L::ERole>(Other)), "role names are unique");
        }
        L::FSettings S; S.LayoutJitter = -2.0f; Expect(Close(L::Sanitize(S).LayoutJitter, 0.0f), "negative jitter clamps to zero");
        S.LayoutJitter = 2.0f; Expect(Close(L::Sanitize(S).LayoutJitter, 1.0f), "large jitter clamps to one");
        S.LayoutJitter = std::numeric_limits<float>::quiet_NaN(); Expect(Close(L::Sanitize(S).LayoutJitter, 1.0f), "nonfinite jitter resets to one");
    }

    bool InfrastructureSame(const std::vector<L::FItem>& A, const std::vector<L::FItem>& B)
    {
        std::vector<L::FItem> X, Y;
        const auto IsInfrastructure = [](L::ERole Role) { return Role == L::ERole::Road || Role == L::ERole::CityWall || Role == L::ERole::CityGate || Role == L::ERole::CityTower || Role == L::ERole::Water || Role == L::ERole::CanalBank || Role == L::ERole::Bridge || Role == L::ERole::Dock; };
        for (const L::FItem& Item : A) if (IsInfrastructure(Item.Role)) X.push_back(Item);
        for (const L::FItem& Item : B) if (IsInfrastructure(Item.Role)) Y.push_back(Item);
        return Same(X, Y);
    }

    bool HousesClearHarborCanals(const std::vector<L::FItem>& Items, float Radius)
    {
        const L::FVector3 Center = L::HarborCenter(Radius);
        for (const L::FItem& Item : Items)
        {
            if (Item.Role != L::ERole::Wall && Item.Role != L::ERole::House) continue;
            const float X = Item.Location.X - Center.X, Y = Item.Location.Y - Center.Y;
            const float Distance = std::sqrt(X * X + Y * Y);
            const float Angle = L::Degrees(std::atan2(Y, X));
            if (Distance < 0.08f * Radius || Distance > 0.78f * Radius) continue;
            for (int Index = 1; Index < 6; ++Index)
            {
                const float Delta = (Angle - L::HarborEdges[Index]) * L::Pi / 180.0f;
                if (std::abs(std::sin(Delta)) * Distance < L::HarborCanalWidth(Radius) * 0.5f + 100.0f) return false;
            }
        }
        return true;
    }

    void TestLargeCities()
    {
        for (L::EFormat Format : {L::EFormat::CityWaltConcentric, L::EFormat::CityPristanFan})
        {
            L::FSettings S; S.Format = Format;
            const L::FSettings Default = L::Sanitize(S);
            Expect(Default.HouseCount == (Format == L::EFormat::CityWaltConcentric ? 1200 : 1020) && Default.DistrictCount == 3 && Close(Default.Radius, 337500.0f), "large city reference defaults");
            S.Radius = 50000.0f; Expect(L::Sanitize(S).HouseCount == 160, "1 km large city default density");
            S.Radius = 100000.0f; Expect(L::Sanitize(S).HouseCount == 160, "2 km large city default density");
            S.HouseCount = 5000; Expect(L::Sanitize(S).HouseCount == 2400, "large city house limit");
            S.HouseCount = 2400; S.bDetails = S.bProps = false; Expect(Houses(Build(S)) == 2400 && AllFinite(Build(S)), "large city maximum remains finite");
            S = {}; S.Format = Format; S.HouseCount = 120; S.LayoutJitter = 0.0f;
            const auto Exact = Build(S);
            S.LayoutJitter = 1.0f; const auto Jitter = Build(S);
            Expect(HousesMoved(Exact, Jitter) && InfrastructureSame(Exact, Jitter), "large city jitter changes houses but not infrastructure");
            S.bHouseWhole = true; const auto Whole = Build(S);
            Expect(Houses(Whole) == 120 && Count(Whole, L::ERole::House) == 120 && Count(Whole, L::ERole::Wall) == 0 && Count(Whole, L::ERole::Roof) == 0, "large city whole houses replace fallback parts");
            S = {}; S.Format = Format; S.HouseCount = 0; S.bCityWalls = false; S.bRoads = false; S.bWater = false; S.bRail = false; S.bCityLandmarks = false; S.bTrees = false; S.bProps = false; S.bVeins = false;
            const auto Empty = Build(S);
            Expect(Houses(Empty) == 0 && Count(Empty, L::ERole::Ground) == 1 && Count(Empty, L::ERole::Road) == 0 && Count(Empty, L::ERole::CityWall) == 0 && Count(Empty, L::ERole::Water) == 0, "large city feature switches preserve only enabled infrastructure");
            S.bGround = false; Expect(Count(Build(S), L::ERole::DistrictGround) == 0, "large city ground switch suppresses district surfaces");
        }

        L::FSettings S; S.Format = L::EFormat::CityWaltConcentric; S.HouseCount = 240; S.Radius = 75000.0f; S.LayoutJitter = 0.0f;
        auto Items = Build(S);
        Expect(Count(Items, L::ERole::Spire) == 1 && Count(Items, L::ERole::CityGate) >= 12 && Count(Items, L::ERole::CityTower) >= 28 && Count(Items, L::ERole::DistrictPlaza) == 3 && Has(Items, L::ERole::Road) && Has(Items, L::ERole::MarketStall), "Walt has triple walls, bastions, gates, plazas and market");
        bool bInner = false, bMiddle = false, bOuter = false, bTall = false, bCitadel = false, bOval = false;
        int Zones[3] = {0, 0, 0};
        for (const L::FItem& Item : Items)
        {
            if (Item.Role == L::ERole::CityWall)
            {
                const float Radius = std::sqrt(Item.Location.X * Item.Location.X + Item.Location.Y * Item.Location.Y / (L::WaltAspect * L::WaltAspect)) / S.Radius;
                bCitadel |= std::abs(Radius - 0.15f) < 0.02f;
                bInner |= std::abs(Radius - 0.36f) < 0.03f;
                bMiddle |= std::abs(Radius - 0.68f) < 0.03f;
                bOuter |= Radius > 0.91f && Radius < 1.01f;
            }
            if (Item.Role == L::ERole::Spire) bTall = Close(Item.Scale.Z, 120.0f);
            if (Item.Role == L::ERole::Ground) bOval = Close(Item.Scale.Y / Item.Scale.X, L::WaltAspect);
            if (Item.Role == L::ERole::DistrictGround && Item.District >= 0 && Item.District < 3) ++Zones[Item.District];
        }
        Expect(bInner && bMiddle && bOuter && bCitadel, "Walt wall belts, citadel and outer bastions are distinct");
        Expect(bOval && Count(Items, L::ERole::DistrictGround) == 20 && Zones[0] > 0 && Zones[1] > 0 && Zones[2] > 0, "Walt oval ground has distinct cold, central and red surfaces");
        const L::FSettings Walt = L::Sanitize(S);
        Expect(L::LargeCityZone(Walt, {-0.60f * S.Radius, 0.10f * S.Radius}) == 0 && L::LargeCityZone(Walt, {0.0f, 0.30f * S.Radius}) == 1 && L::LargeCityZone(Walt, {0.60f * S.Radius, 0.10f * S.Radius}) == 2, "Walt palette follows left, center and right reference zones");
        Expect(bTall, "large Walt spire is 120 m");
        S.bSpireWhole = true; S.bLandmarkWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Spire) == 1 && Count(Items, L::ERole::Landmark) == 0 && Count(Items, L::ERole::MetalCore) == 0, "large Walt specific spire takes precedence");
        S.bSpireWhole = false; Items = Build(S);
        Expect(Count(Items, L::ERole::Landmark) == 1 && Count(Items, L::ERole::Spire) == 0, "large Walt legacy landmark remains available");

        S = {}; S.Format = L::EFormat::CityPristanFan; S.HouseCount = 1200; S.Radius = 75000.0f; S.LayoutJitter = 0.0f;
        Items = Build(S);
        Expect(Count(Items, L::ERole::Water) == 6 && Count(Items, L::ERole::CanalBank) == 11 && Count(Items, L::ERole::Bridge) >= 15 && Count(Items, L::ERole::Dock) == 5, "Pristan has basin, five fan canals, banks, bridges and docks");
        Expect(Count(Items, L::ERole::Crane) == 3 && Count(Items, L::ERole::FireRedoubt) == 2 && Count(Items, L::ERole::Station) == 1 && Count(Items, L::ERole::Rail) == 2 && Count(Items, L::ERole::Ferry) == 1, "Pristan has port infrastructure and rail");
        Expect(Count(Items, L::ERole::DistrictPlaza) == 3 && Count(Items, L::ERole::MarketStall) == 8 && Has(Items, L::ERole::Boardwalk) && Has(Items, L::ERole::Industrial, 4), "Pristan has district plazas, fish market, boardwalk and warehouses");
        Expect(HousesClearHarborCanals(Items, 75000.0f), "Pristan housing stays off canal corridors");
        Expect(L::HarborGridCount(1200) == 64 && Count(Items, L::ERole::DistrictGround) == 1, "Pristan has 64 grid homes and a red district surface");
        int Grid = 0, GridX[8] = {}, GridY[8] = {};
        for (const L::FItem& Item : Items)
        {
            if ((Item.Role == L::ERole::Wall || Item.Role == L::ERole::House) && L::InHarborGrid(S.Radius, Item.Location))
            {
                ++Grid;
                const int X = static_cast<int>(std::floor((Item.Location.X / S.Radius - 0.32f) / 0.29f * 7.0f + 0.5f));
                const int Y = static_cast<int>(std::floor((Item.Location.Y / S.Radius - 0.05f) / 0.30f * 7.0f + 0.5f));
                if (X >= 0 && X < 8 && Y >= 0 && Y < 8) { ++GridX[X]; ++GridY[Y]; }
                Expect((Close(Item.Yaw, 0.0f) || Close(std::abs(Item.Yaw), 180.0f)) && Item.District == 2, "Pristan rectangular district homes face their street and belong to district two");
            }
        }
        bool bGrid = Grid == 64;
        for (int Index = 0; Index < 8; ++Index) bGrid = bGrid && GridX[Index] == 8 && GridY[Index] == 8;
        Expect(bGrid, "Pristan red district is a rectangular eight by eight grid");
        const L::FSettings Harbor = L::Sanitize(S);
        Expect(L::LargeCityZone(Harbor, {0.45f * S.Radius, 0.20f * S.Radius}) == 2 && L::LargeCityZone(Harbor, {-0.10f * S.Radius, 0.20f * S.Radius}) == -1, "Pristan red palette is limited to the right-hand rectangle");
        S.LayoutJitter = 1.0f; Items = Build(S);
        Expect(HousesClearHarborCanals(Items, 75000.0f), "Pristan jitter preserves canal clearance");
        int JitterGrid = 0;
        for (const L::FItem& Item : Items) if ((Item.Role == L::ERole::Wall || Item.Role == L::ERole::House) && L::InHarborGrid(S.Radius, Item.Location)) ++JitterGrid;
        Expect(JitterGrid == 64, "Pristan jitter preserves rectangular district clearance");
        S.bWater = false; Items = Build(S);
        Expect(Count(Items, L::ERole::Water) == 0 && Count(Items, L::ERole::CanalBank) == 0 && Count(Items, L::ERole::Bridge) == 0 && Count(Items, L::ERole::Dock) == 0 && Count(Items, L::ERole::Ferry) == 0 && Count(Items, L::ERole::Boardwalk) == 0, "Pristan water switch suppresses all harbor infrastructure");
        S.bWater = true; S.bCraneWhole = S.bFireRedoubtWhole = S.bStationWhole = true; S.bLandmarkWhole = true; Items = Build(S);
        Expect(Count(Items, L::ERole::Crane) == 3 && Count(Items, L::ERole::FireRedoubt) == 2 && Count(Items, L::ERole::Station) == 1 && Count(Items, L::ERole::Mast) == 0 && Count(Items, L::ERole::Landmark) == 1, "Pristan whole meshes preserve counts and suppress station detail");
        for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Crane || Item.Role == L::ERole::FireRedoubt || Item.Role == L::ERole::Station) Expect(Same(Item.Scale, {1.0f, 1.0f, 1.0f}), "Pristan whole infrastructure uses unit scale");

        for (const auto& Pair : {std::pair<L::EFormat, L::EFormat>{L::EFormat::CityConcentric, L::EFormat::CityWaltConcentric}, std::pair<L::EFormat, L::EFormat>{L::EFormat::CityCanal, L::EFormat::CityPristanFan}})
        {
            S = {}; S.Format = Pair.first; S.Radius = 337500.0f; S.DistrictCount = 3; S.HouseCount = 120;
            const auto LegacyLarge = Build(S);
            S.Format = Pair.second; const auto Dedicated = Build(S);
            Expect(Same(LegacyLarge, Dedicated), "legacy large-radius mode matches dedicated preset");
            S = {}; S.Format = Pair.first; S.HouseCount = 500; const L::FSettings Auto = L::Sanitize(S);
            Expect(L::IsLargeCity(Auto) && Close(Auto.Radius, 337500.0f) && Auto.HouseCount == 500, "legacy high house count opts into large radius");
            S.Radius = 5000.0f; S.HouseCount = 500; Expect(L::Sanitize(S).HouseCount == 160, "legacy compact mode retains 160 house cap");
        }
    }

    void TestEnvironmentSplines()
    {
        L::FSettings S; S.bUseStreetSplines = true; S.bReplaceProceduralRoads = true;
        S.Streets.push_back({{{-3000.0f, 0.0f, 0.0f}, {3000.0f, 0.0f, 0.0f}}, false});
        S.bUseStreamSpline = true; S.bReplaceProceduralWater = true; S.Stream = {{{0.0f, -3000.0f, 0.0f}, {0.0f, 3000.0f, 0.0f}}, false};
        const auto Items = Build(S);
        Expect(Houses(Items) == 36 && Count(Items, L::ERole::Road) == 1 && Count(Items, L::ERole::Water) == 1 && Count(Items, L::ERole::CanalBank) == 2 && Count(Items, L::ERole::Bridge) == 1, "spline replacement produces roads, stream, banks and a bridge");
        bool bSpline = true, bHousesClear = true, bTreesClear = true;
        for (const L::FItem& Item : Items)
        {
            if (Item.Role == L::ERole::Road || Item.Role == L::ERole::Water || Item.Role == L::ERole::CanalBank || Item.Role == L::ERole::Bridge) bSpline = bSpline && Item.bSplineGenerated;
            if (L::IsPrimaryHouse(Item.Role) && Item.HouseIndex >= 0) bHousesClear = bHousesClear && !L::PathBlocked(S, Item.HouseAnchor, 200.0f + S.HousePathClearance);
            if (L::IsTreeRoot(Item.Role)) bTreesClear = bTreesClear && !L::PathBlocked(S, Item.Location, 160.0f * S.TreeScale);
        }
        Expect(bSpline && bHousesClear && bTreesClear, "spline metadata and house/tree clearance are preserved");
        S.bReplaceProceduralRoads = false; S.bUseStreamSpline = false;
        Expect(Count(Build(S), L::ERole::Road) == 3, "spline roads are additive unless replacement is enabled");
        S.Streets.clear(); S.Streets.push_back({{{-500.0f, -500.0f, 0.0f}, {500.0f, -500.0f, 0.0f}, {500.0f, 500.0f, 0.0f}, {-500.0f, 500.0f, 0.0f}}, true});
        S.bReplaceProceduralRoads = true;
        Expect(Count(Build(S), L::ERole::Road) == 4, "closed street spline emits its closing segment");
        S.bRoads = false; Expect(Count(Build(S), L::ERole::Road) == 0, "road feature switch also suppresses spline roads");
        S.bRoads = true; S.Streets = {{{{0.0f, 0.0f, 0.0f}, {std::numeric_limits<float>::infinity(), 1.0f, 0.0f}, {2.0f, 2.0f, 0.0f}}, false}};
        Expect(!L::ValidPath(S.Streets[0]) && Count(Build(S), L::ERole::Road) == 2 && AllFinite(Build(S)), "invalid spline samples are rejected without removing procedural roads or emitting non-finite geometry");
    }

    void TestTerrainProjectionAndDeformation()
    {
        L::FSettings S; S.LandscapeMode = L::ELandscapeMode::Snap; S.LandscapeOffset = 10.0f;
        std::vector<L::FItem> Items;
        Items.push_back(L::PathItem(S, L::ERole::Road, {0.0f, 0.0f, 900.0f}, {1000.0f, 0.0f, 900.0f}, 180.0f, 10.0f, 1, 3.0f));
        L::ProjectTerrain(S, Items, [](float, float, float& Z) { Z = 1000.0f; return true; });
        Expect(Close(Items[0].Location.Z, 1013.0f) && Close(Items[0].Pitch, 0.0f), "spline Z is not double-applied in Snap mode");
        S.LandscapeMode = L::ELandscapeMode::Conform; Items.clear();
        Items.push_back(L::PathItem(S, L::ERole::Road, {0.0f, 0.0f, 900.0f}, {1000.0f, 0.0f, 900.0f}, 180.0f, 10.0f, 1, 3.0f));
        L::ProjectTerrain(S, Items, [](float X, float Y, float& Z) { Z = 0.1f * X + 0.2f * Y; return true; });
        Expect(Close(Items[0].Location.Z, 63.0f) && Close(Items[0].Pitch, L::Degrees(std::atan(0.1f))) && Items[0].Scale.X > 10.0f, "Conform follows terrain slope and compensates segment length");
        Items.clear(); Items.push_back({L::ERole::House, {100.0f, 100.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 1, 0, 3, {100.0f, 100.0f, 0.0f}});
        L::ProjectTerrain(S, Items, [](float X, float Y, float& Z) { Z = 0.1f * X + 0.2f * Y; return true; });
        const float Length = std::sqrt(1.05f);
        Expect(Close(Items[0].Location.Z, 40.0f) && Close(Items[0].TerrainNormal.X, -0.1f / Length) && Close(Items[0].TerrainNormal.Y, -0.2f / Length), "house terrain normal and anchor height match the slope");
        int Samples = 0; Items.clear();
        Items.push_back({L::ERole::Wall, {100.0f, 100.0f, 100.0f}, {4.0f, 3.5f, 2.0f}, 0.0f, 0.0f, 0.0f, 1, 0, 3, {100.0f, 100.0f, 0.0f}});
        Items.push_back({L::ERole::Roof, {100.0f, 100.0f, 250.0f}, {4.0f, 2.0f, 0.2f}, 0.0f, 0.0f, 0.0f, 2, 0, 3, {100.0f, 100.0f, 0.0f}});
        L::ProjectTerrain(S, Items, [&Samples](float X, float Y, float& Z) { ++Samples; Z = 0.1f * X + 0.2f * Y; return true; });
        Expect(Samples == 5 && Close(Items[0].Location.Z, 140.0f) && Close(Items[1].Location.Z, 290.0f), "house parts share cached anchor and slope samples");
        Items.clear(); Items.push_back({L::ERole::House, {100.0f, 100.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 1, 0, 3, {100.0f, 100.0f, 0.0f}});
        S.MaxSlopeDegrees = 5.0f; Items[0].TerrainNormal = {0.0f, 0.0f, 1.0f}; Items[0].Location.Z = 0.0f; Items[0].HouseAnchor.Z = 0.0f;
        L::ProjectTerrain(S, Items, [](float X, float Y, float& Z) { Z = 0.1f * X + 0.2f * Y; return true; });
        Expect(Close(Items[0].TerrainNormal.Z, 1.0f), "steep slopes keep houses upright above the configured limit");
        S = {}; S.DeformationMode = L::EDeformationMode::BuildingPads; S.bRoads = false;
        Items.clear(); Items.push_back({L::ERole::House, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 1, 0, 0, {0.0f, 0.0f, 0.0f}});
        const L::FTerrainIndex Index(S, Items);
        const auto Sample = [](float, float) { return 100.0f; };
        const auto Indexed = L::EvaluateTerrain(S, Items, {0.0f, 0.0f, 0.0f}, Sample, 100.0f, &Index);
        const auto Brute = L::EvaluateTerrain(S, Items, {0.0f, 0.0f, 0.0f}, Sample, 100.0f);
        Expect(Indexed.Weight > 0.0f && Close(Indexed.Target, Brute.Target) && Indexed.Priority == 4, "building pad influence matches indexed and brute evaluation");
    }

    void TestDistrictMeshesAndHistoricalLayout()
    {
        L::FSettings S; S.Format = L::EFormat::CityGrid; S.HouseCount = 24; S.DistrictCount = 4; S.DistrictTypes[0] = L::EDistrictType::Noble; S.DistrictHouseMeshes[0] = true;
        auto Items = Build(S);
        bool bDistrict = true;
        for (const L::FItem& Item : Items) if (Item.HouseIndex >= 0)
        {
            if (Item.District == 0) bDistrict = bDistrict && Item.Role != L::ERole::Wall && Item.DistrictType == L::EDistrictType::Noble && Item.HouseVariant == -1;
        }
        Expect(bDistrict && Count(Items, L::ERole::House) > 0 && Count(Items, L::ERole::Wall) > 0, "district meshes and types are independent per district");
        S.HouseVariants[0] = true; S.HouseVariants[2] = true; Items = Build(S);
        bool bVariants = true;
        for (const L::FItem& Item : Items) if (Item.HouseIndex >= 0 && Item.District != 0) bVariants = bVariants && (Item.HouseVariant == 1 || Item.HouseVariant == 3);
        Expect(bVariants && Count(Items, L::ERole::House) == 24, "house variants are deterministic and district meshes take priority");
        S = {}; S.bHistoricalLayout = true; S.bAlignHousesToStreets = true; S.bRoads = true;
        Items.clear();
        Items.push_back({L::ERole::Road, {0.0f, 0.0f, 0.0f}, {10.0f, 1.8f, 0.1f}, 0.0f, 0.0f, 0.0f, 1, 0});
        Items.push_back({L::ERole::Wall, {0.0f, 0.0f, 100.0f}, {4.0f, 3.5f, 2.0f}, 0.0f, 0.0f, 0.0f, 2, 0, 1, {0.0f, 0.0f, 0.0f}});
        Items.push_back({L::ERole::Roof, {0.0f, 0.0f, 250.0f}, {4.0f, 2.0f, 0.2f}, 0.0f, 0.0f, 0.0f, 3, 0, 1, {0.0f, 0.0f, 0.0f}});
        L::RelocateHouses(S, Items);
        Expect(L::Distance2D(Items[1].HouseAnchor, {0.0f, 0.0f, 0.0f}) > 0.0f && Close(Items[2].Location.Z - Items[1].Location.Z, 150.0f) && Close(Items[2].Yaw, Items[1].Yaw), "historical layout relocates the whole house away from procedural roads");
        S = {}; const auto Default = Build(S); S.bHistoricalLayout = true; const auto Historical = Build(S);
        Expect(!Same(Default, Historical), "historical layout changes tree and house placement only when enabled");
        S = {}; S.DistrictHouseMeshes[0] = true; Items.clear();
        Items.push_back({L::ERole::Wall, {0.0f, 0.0f, 100.0f}, {4.0f, 3.5f, 2.0f}, 0.0f, 0.0f, 0.0f, 1, 0, 1, {0.0f, 0.0f, 0.0f}});
        Items.push_back({L::ERole::Roof, {0.0f, 0.0f, 250.0f}, {4.0f, 2.0f, 0.2f}, 0.0f, 0.0f, 0.0f, 2, 0, 1, {0.0f, 0.0f, 0.0f}});
        L::NormalizeHouseMeshes(S, Items);
        Expect(Count(Items, L::ERole::House) == 1 && Count(Items, L::ERole::Wall) == 0 && Count(Items, L::ERole::Roof) == 0, "relocated houses adopt a district whole mesh without leftover fallback parts");
        S.DistrictHouseMeshes[0] = false; Items.clear();
        Items.push_back({L::ERole::House, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 1, 0, 1, {0.0f, 0.0f, 0.0f}});
        L::NormalizeHouseMeshes(S, Items);
        Expect(Count(Items, L::ERole::Wall) == 1 && Count(Items, L::ERole::Roof) == 2, "relocated houses restore fallback parts when leaving a district mesh");
        S = {}; S.Format = L::EFormat::CityGrid; S.HouseCount = 1; S.DistrictHouseMeshes[0] = true; S.bHouseFloorWhole = true; S.bHouseRoofWhole = true;
        Items.clear(); Items.push_back({L::ERole::House, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 1, 1, 0, {0.0f, 0.0f, 0.0f}});
        L::NormalizeHouseMeshes(S, Items);
        Expect(Count(Items, L::ERole::House) == 1 && Count(Items, L::ERole::HouseFloor) == 2 && Count(Items, L::ERole::HouseRoof) == 1, "relocated houses leaving a district mesh restore modular city floors and roof");
    }

    void TestWallAndRoadModules()
    {
        L::FSettings S; S.bCityWallMeshCustom = true; S.CityWallMeshSize = {400.0f, 60.0f, 300.0f}; S.CityWallMeshCenter = {200.0f, 0.0f, 150.0f};
        std::vector<L::FItem> Items{{L::ERole::CityWall, {500.0f, 0.0f, 200.0f}, {10.0f, 0.65f, 4.0f}, 0.0f, 0.0f, 0.0f, 42, 2}};
        L::RepeatCityWalls(S, Items);
        Expect(Items.size() == 3, "wall modules repeat according to their native X extent");
        bool bCoverage = true, bNative = true, bPivot = true;
        for (std::size_t Index = 0; Index < Items.size(); ++Index)
        {
            const L::FItem& Item = Items[Index];
            L::FVector3 A, B; L::ItemSegment(Item, A, B);
            bCoverage = bCoverage && Close(L::Distance2D(A, B), 400.0f) && Item.bWallModule && Item.District == 2;
            bNative = bNative && Same(Item.Scale, {1.0f, 1.0f, 1.0f});
            bPivot = bPivot && Close(Item.Location.X, static_cast<float>(Index) * 300.0f) && Close(Item.Location.Z, 0.0f);
        }
        Expect(bCoverage && Close(Items.front().SegmentA.X, 0.0f) && Close(Items.back().SegmentB.X, 1000.0f), "wall modules overlap at the remainder and cover both endpoints");
        Expect(bNative && bPivot, "custom wall modules preserve native scale and compensate a start/base pivot");
        S.bCityWallMeshCustom = false; S.CityWallMeshSize = {100.0f, 100.0f, 100.0f}; S.CityWallMeshCenter = {};
        Items = {{L::ERole::CityWall, {500.0f, 0.0f, 200.0f}, {10.0f, 0.65f, 4.0f}, 0.0f, 0.0f, 0.0f, 42, 2}};
        L::RepeatCityWalls(S, Items);
        Expect(Items.size() == 10 && Close(Items[0].Scale.X, 1.0f) && Close(Items[0].Scale.Y, 0.65f) && Close(Items[0].Scale.Z, 4.0f), "fallback wall uses 100 cm modules and retains procedural cross section");

        S.bRoadMeshCustom = true; S.RoadMeshSize = {400.0f, 200.0f, 20.0f}; S.RoadMeshCenter = {200.0f, 0.0f, 10.0f};
        Items = {{L::ERole::Road, {500.0f, 0.0f, 3.0f}, {10.0f, 1.8f, 0.1f}, 0.0f, 0.0f, 0.0f, 43}};
        L::SplitTerrainSegments(S, Items);
        Expect(Items.size() == 3 && Close(Items[0].Scale.X, 1.0f) && Close(Items[1].Scale.X, 1.0f) && Close(Items[2].Scale.X, 0.5f), "custom roads tile by native length and only shorten the final remainder");
        Expect(Close(Items[0].Scale.Y, 0.9f) && Close(Items[0].Scale.Z, 0.5f) && Close(Items[0].Location.X, 0.0f) && Close(Items[0].Location.Z, -2.0f), "road width/thickness and off-center pivot use real mesh bounds");
        Expect(Close(Items[0].SegmentA.X, 0.0f) && Close(Items[1].SegmentA.X, 400.0f) && Close(Items[2].SegmentB.X, 1000.0f), "custom road modules retain exact endpoint geometry");
        Items = {{L::ERole::Platform, {500.0f, 0.0f, 3.0f}, {10.0f, 1.8f, 0.1f}, 0.0f, 0.0f, 0.0f, 44}};
        L::SplitTerrainSegments(S, Items);
        Expect(Items.size() == 3 && Items[0].Role == L::ERole::Platform && Close(Items[2].Scale.X, 0.5f) && Close(Items[0].Location.X, 0.0f), "platforms use the same road mesh tiling and pivot compensation");
        S.bCityWallMeshCustom = true; S.CityWallMeshSize = {400.0f, 60.0f, 300.0f}; S.CityWallMeshCenter = {};
        Items = {{L::ERole::CityWall, {400.05f, 0.0f, 200.0f}, {8.001f, 0.65f, 4.0f}, 0.0f, 0.0f, 0.0f, 45}};
        L::RepeatCityWalls(S, Items);
        Expect(Items.size() == 3 && Close(Items.back().SegmentB.X, 800.1f, 0.001f) && Items[1].SegmentB.X > Items[2].SegmentA.X, "even a sub-centimeter wall remainder is covered without stretching");
        Items = {{L::ERole::CityWall, {0.0f, 0.0f, 200.0f}, {8.1f, 0.65f, 4.0f}, 30.0f, 0.0f, 0.0f, 46}};
        L::RepeatCityWalls(S, Items);
        const float ModuleLength = std::sqrt((Items[0].SegmentB.X - Items[0].SegmentA.X) * (Items[0].SegmentB.X - Items[0].SegmentA.X) + (Items[0].SegmentB.Z - Items[0].SegmentA.Z) * (Items[0].SegmentB.Z - Items[0].SegmentA.Z));
        Expect(Items.size() == 3 && Close(ModuleLength, 400.0f, 0.001f) && Close(Items[0].Pitch, 30.0f) && Close(Items[0].Scale.X, 1.0f), "sloped wall endpoints are covered using native 3D module length");
        Expect(Same(L::RotateItemLocal({1.0f, 0.0f, 0.0f}, 0.0f, 90.0f, 0.0f), {0.0f, 1.0f, 0.0f}) && Same(L::RotateItemLocal({1.0f, 0.0f, 0.0f}, 90.0f, 0.0f, 0.0f), {0.0f, 0.0f, 1.0f}) && Same(L::RotateItemLocal({0.0f, 1.0f, 0.0f}, 0.0f, 0.0f, 90.0f), {0.0f, 0.0f, -1.0f}), "pivot rotation matches Unreal pitch yaw and roll axes");
    }

    void TestDistrictStreetFrontage()
    {
        L::FSettings S; S.Format = L::EFormat::CityGrid; S.DistrictCount = 4; S.HouseCount = 1;
        std::vector<L::FItem> Items;
        Items.push_back({L::ERole::Road, {0.0f, 0.0f, 3.0f}, {20.0f, 1.8f, 0.1f}, 0.0f, 0.0f, 0.0f, 1, 0});
        Items.push_back({L::ERole::Wall, {0.0f, 900.0f, 100.0f}, {4.0f, 3.5f, 2.0f}, 0.0f, 0.0f, 0.0f, 2, 3, 1, {0.0f, 900.0f, 0.0f}});
        Items.push_back({L::ERole::Roof, {0.0f, 900.0f, 250.0f}, {4.0f, 2.0f, 0.2f}, 0.0f, 0.0f, 0.0f, 3, 3, 1, {0.0f, 900.0f, 0.0f}});
        L::RelocateHouses(S, Items);
        Expect(Close(Items[1].HouseAnchor.Y, 395.0f) && Close(Items[1].Yaw, -90.0f) && Items[1].District == 3, "district house is moved to street frontage and faces the road");
        Expect(Close(Items[2].Location.Y, 395.0f) && Close(Items[2].Location.Z - Items[1].Location.Z, 150.0f) && Close(Items[2].Yaw, -90.0f), "house parts move and rotate together with their anchor");
        S.bAlignHousesToStreets = false; Items.clear();
        Items.push_back({L::ERole::Road, {0.0f, 0.0f, 3.0f}, {20.0f, 1.8f, 0.1f}, 0.0f, 0.0f, 0.0f, 1, 0});
        Items.push_back({L::ERole::Wall, {0.0f, 900.0f, 100.0f}, {4.0f, 3.5f, 2.0f}, 0.0f, 0.0f, 0.0f, 2, 3, 1, {0.0f, 900.0f, 0.0f}});
        L::RelocateHouses(S, Items);
        Expect(Close(Items[1].HouseAnchor.Y, 900.0f) && Close(Items[1].Yaw, 0.0f), "disabling street alignment preserves procedural plot positions");
        S.bAlignHousesToStreets = true; S.HouseCount = 48; S.LayoutJitter = 0.0f;
        Items = Build(S); const auto Roads = L::CollectRoads(S, Items);
        int Frontage = 0, Total = 0;
        for (const L::FItem& Item : Items) if (L::IsPrimaryHouse(Item.Role))
        {
            ++Total; const L::FRoadMatch Road = L::ClosestRoad(S, Roads, Item.HouseAnchor, Item.HouseIndex);
            if (Road.Closest.Segment >= 0 && std::abs(Road.Closest.Distance - (Road.Width * 0.5f + L::HouseFront(Item) * 0.5f + S.HousePathClearance + 5.0f)) < 70.0f) ++Frontage;
        }
        Expect(Total == 48 && Frontage >= 40, "procedural grid districts fill street frontage instead of block centers");
    }

    void TestHouseSeparation()
    {
        // Primary houses store the footprint in scene units: 640 x 460 at lot factor 1.
        L::FItem A{L::ERole::House, {}, {6.4f, 4.6f, 2.9f}, 0.0f, 0.0f, 0.0f, 1, 0, 0, {}};
        L::FItem B{L::ERole::House, {630.0f, 0.0f, 0.0f}, {6.4f, 4.6f, 2.9f}, 0.0f, 0.0f, 0.0f, 2, 0, 1, {630.0f, 0.0f, 0.0f}};
        Expect(Close(L::HouseSeparation(A, B), -10.0f) && Close(FootprintGap(A, B), -10.0f), "axis-aligned house separation reports shallowest penetration");
        B.HouseAnchor = {660.0f, 0.0f, 0.0f};
        Expect(L::HouseSeparation(A, B) > 0.0f, "axis-aligned house separation detects a clear gap");
        B.HouseAnchor = {300.0f, 300.0f, 0.0f}; B.Yaw = 45.0f;
        Expect(L::HouseSeparation(A, B) < 0.0f && FootprintGap(A, B) < 0.0f, "rotated house footprints detect corner overlap");
        B.HouseAnchor = {600.0f, 600.0f, 0.0f};
        Expect(L::HouseSeparation(A, B) > 0.0f && FootprintGap(A, B) > 0.0f, "rotated house footprints detect diagonal clearance");

        L::FSettings S; S.Format = L::EFormat::VillageRiver;
        const auto River = Build(S);
        Expect(HouseOverlaps(River) == 0, "river houses separate without losing the single street format");
        bool bParts = true;
        std::vector<L::FItem> Primaries;
        for (const L::FItem& Item : River) if (L::IsPrimaryHouse(Item.Role) && Item.HouseIndex >= 0) Primaries.push_back(Item);
        for (const L::FItem& Item : River) if (Item.HouseIndex >= 0 && Item.Role != L::ERole::Wall && Item.Role != L::ERole::House)
        {
            const auto Primary = std::find_if(Primaries.begin(), Primaries.end(), [&](const L::FItem& House) { return House.HouseIndex == Item.HouseIndex; });
            if (Primary != Primaries.end()) bParts = bParts && Same(Item.HouseAnchor, Primary->HouseAnchor);
        }
        Expect(bParts, "separation moves house parts with their primary anchor");
        S.bAlignHousesToStreets = false;
        const auto Raw = Build(S); const L::FSettings Safe = L::Sanitize(S);
        bool bRaw = true;
        for (const L::FItem& Item : Raw) if (L::IsPrimaryHouse(Item.Role) && Item.HouseIndex >= 0)
            bRaw = bRaw && Same(Item.HouseAnchor, L::JitterPlot(Safe, L::PlotFor(Safe, Item.HouseIndex), Item.HouseIndex).Center);
        Expect(bRaw, "disabling alignment preserves raw village plots");
        S.bAlignHousesToStreets = true; S.bRoads = false;
        Expect(HouseOverlaps(Build(S)) == 0, "village house separation does not require procedural roads");
        S.bRoads = true; S.bHouseWhole = true;
        Expect(HouseOverlaps(Build(S)) == 0, "whole village houses use the same physical separation");

        for (L::EFormat Format : {L::EFormat::TownDunesCaravan, L::EFormat::TownSteppeRing, L::EFormat::VillageMarshPump, L::EFormat::TownCrossingFerry})
        {
            S = {}; S.Format = Format;
            for (int Seed = 0; Seed < 20; ++Seed)
            {
                S.Seed = Seed;
                const auto Items = Build(S);
                Expect(HouseOverlaps(Items) == 0, "compact corner, ring, marsh and ferry houses stay separated across seeds");
            }
            for (int Seed : {42, 1338, 9999})
            {
                S.Seed = Seed;
                const auto Items = Build(S);
                Expect(HouseOverlaps(Items) == 0, "compact corner, ring, marsh and ferry houses stay separated across seeds");
            }
        }

        S = {}; S.Format = L::EFormat::CityPristanFan; S.HouseCount = 1200; S.Radius = 75000.0f; S.LayoutJitter = 0.0f;
        const L::FSettings Harbor = L::Sanitize(S);
        const float Span = L::HarborEdges[4] - L::HarborEdges[3];
        const float Margin = L::HarborMargin(Harbor.Radius, L::HarborRows[5], Span, Harbor.StreetWidth);
        Expect(Close(L::HarborFanRange(Harbor, 5, 3, Margin).Available, 0.0f), "Pristan does not allocate a fully blocked grid sector");
        float RowRadius = L::HarborRows[5];
        L::HarborFanAngle(Harbor, 5, 3, Margin, 0, 1, RowRadius);
        Expect(Close(RowRadius, L::HarborRows[5]), "Pristan fan allocation preserves the original row radius");
        for (int Row : {4, 6})
        {
            const float RowMargin = L::HarborMargin(Harbor.Radius, L::HarborRows[Row], Span, Harbor.StreetWidth);
            const float Available = L::HarborFanRange(Harbor, Row, 3, RowMargin).Available;
            Expect(Available > 0.0f && Available < Span * 0.5f, "Pristan allocates only the exposed part of a grid-overlapping sector");
        }
        bool bRows = true, bGridClear = true;
        for (int Index = L::HarborGridCount(Harbor.HouseCount); Index < Harbor.HouseCount; ++Index)
        {
            const L::FPlot Plot = L::LargeCityPlot(Harbor, Index);
            const float Radius = L::Distance2D(Plot.Center, L::HarborCenter(Harbor.Radius)) / Harbor.Radius;
            bool bKnown = false;
            for (float Row : L::HarborRows) bKnown = bKnown || Close(Radius, Row, 0.001f);
            bRows = bRows && bKnown;
            bGridClear = bGridClear && !L::InHarborGrid(Harbor.Radius, Plot.Center, 0.018f);
        }
        Expect(bRows && bGridClear, "Pristan fan houses retain their rows and never collapse into the red grid");
    }

    void TestAdaptivePlotsAndSupports()
    {
        for (bool Industrial : {false, true}) for (int Count = 1; Count <= 160; ++Count)
        {
            const int Side = L::GridSide(Count, Industrial);
            const float Step = std::max(1800.0f * 1.68f / static_cast<float>(Side - 1), 2600.0f);
            std::set<std::pair<float, float>> Points;
            bool bValid = Side >= 3 && Side % 2 == 1;
            for (int Index = 0; Index < Count; ++Index)
            {
                const L::FVector3 P = L::GridAt(Index, Count, 1800.0f, Industrial);
                Points.emplace(P.X, P.Y);
                bValid = bValid && std::abs(P.X) > 0.1f && std::abs(P.Y) > 0.1f;
                if (Industrial) bValid = bValid && !(P.X > Step + 0.1f && P.Y > Step + 0.1f);
            }
            Expect(bValid && Points.size() == static_cast<std::size_t>(Count), "grid capacity keeps every plot distinct and off the central streets");
        }
        Expect(L::GridSide(5) == 5 && L::GridSide(17) == 7 && L::GridSide(5, true) == 5, "small grid counts expand when central streets or the industrial corner remove capacity");
        Expect(Same(L::GridAt(-1, 5, 1800.0f), {}) && Same(L::GridAt(5, 5, 1800.0f), {}) && Same(L::GridAt(0, 0, 1800.0f), {}), "invalid grid indices remain empty instead of aliasing a house plot");

        for (L::EFormat Format : {L::EFormat::CityTerraces, L::EFormat::CityGlacier}) for (int Count : {2, 3, 8, 32})
        {
            L::FSettings S; S.Format = Format; S.HouseCount = Count;
            S = L::Sanitize(S);
            bool bClear = true;
            for (int Index = 0; Index < Count; ++Index)
            {
                const L::FPlot Plot = L::PlotFor(S, Index);
                bClear = bClear && L::Distance2D(Plot.Center, {}) > 1.0f && L::Distance2D(L::JitterPlot(S, Plot, Index).Center, {}) > 1.0f;
            }
            Expect(bClear, "terrace and glacier plots never place a house on the central crossing");
        }
        L::FSettings S; S.Format = L::EFormat::CityTerraces; S.HouseCount = 5; S.DistrictCount = 5; S = L::Sanitize(S);
        Expect(L::PlotFor(S, 2).Center.X > 0.0f && Close(L::PlotFor(S, 2).Center.Y, 0.0f), "a five-tier terrace staggers its center plot without changing the tier height");

        struct FCase { L::EFormat Format; int Count; };
        const FCase Cases[] = {{L::EFormat::VillageStation, 24}, {L::EFormat::VillageRiver, 32}, {L::EFormat::VillageRiver, 48}, {L::EFormat::VillageRiver, 72}, {L::EFormat::VillageMarsh, 40}, {L::EFormat::VillageMarsh, 48}, {L::EFormat::TownGrid, 96}, {L::EFormat::CityGrid, 72}, {L::EFormat::TownSteppeRing, 32}, {L::EFormat::VillageHill, 32}, {L::EFormat::VillageHill, 48}, {L::EFormat::VillageSteppeMill, 32}, {L::EFormat::VillageSteppeMill, 48}, {L::EFormat::VillageSteppeFort, 32}, {L::EFormat::VillageSteppeFort, 48}, {L::EFormat::VillageSteppeFort, 72}, {L::EFormat::VillageMarshPump, 24}, {L::EFormat::VillageMarshPump, 32}, {L::EFormat::VillageMarshPump, 48}, {L::EFormat::VillageMarshPump, 72}, {L::EFormat::TownGovernorate, 32}, {L::EFormat::TownCrossingFerry, 48}, {L::EFormat::TownCrossingFerry, 72}, {L::EFormat::TownCrossingFerry, 96}};
        for (const FCase& Test : Cases) for (int Seed : {0, 3, 5, 14, 42, 1337, 1338, 9999})
        {
            S = {}; S.Format = Test.Format; S.HouseCount = Test.Count; S.Seed = Seed;
            S.bTrees = false; S.bFences = false; S.bCourtyards = false; S.bStreetFurniture = false; S.bProps = false; S.bInteriors = false; S.bDetails = false; S.bStreetDetails = false; S.SettlementDensity = 0.0f;
            const std::vector<L::FItem> Items = Build(S);
            Expect(Houses(Items) == Test.Count && HouseOverlaps(Items) == 0, "moderate custom counts keep all house footprints separated across seeds");
            if (L::IsVillage(Test.Format))
            {
                bool bSingleDistrict = true;
                for (const L::FItem& Item : Items) if (Item.HouseIndex >= 0) bSingleDistrict = bSingleDistrict && Item.District == 0;
                Expect(bSingleDistrict, "adaptive village rows and rings retain the single village district");
            }
        }

        S = {}; S.Format = L::EFormat::VillageMarsh; S.HouseCount = 40; S.bHouseWhole = true; S.bTrees = false; S.bFences = false; S.bCourtyards = false; S.bStreetFurniture = false; S.bProps = false; S.bInteriors = false; S.bDetails = false; S.bStreetDetails = false; S.SettlementDensity = 0.0f;
        S = L::Sanitize(S);
        std::vector<L::FItem> Items = Build(S);
        Expect(Count(Items, L::ERole::Stilt) == 4 * S.HouseCount, "all marsh houses retain four structural stilts at custom density");
        const auto SupportsMatch = [&](const std::vector<L::FItem>& Values)
        {
            std::vector<int> Counts(static_cast<std::size_t>(S.HouseCount), 0);
            bool bMatch = true;
            for (const L::FItem& Item : Values) if (Item.Role == L::ERole::Stilt)
            {
                if (Item.HouseIndex < 0 || Item.HouseIndex >= S.HouseCount) { bMatch = false; continue; }
                ++Counts[Item.HouseIndex];
                const auto House = std::find_if(Values.begin(), Values.end(), [&](const L::FItem& Other) { return L::IsPrimaryHouse(Other.Role) && Other.HouseIndex == Item.HouseIndex; });
                if (House == Values.end()) { bMatch = false; continue; }
                float ShapeWidth = 640.0f, ShapeDepth = 460.0f;
                L::HouseShapeDims(House->HouseIndex, ShapeWidth, ShapeDepth);
                // Whole-house and wall items both encode the footprint in scene units
                // (Scale.X == Width/100 * lot factor), so the lot factor is Width/100 removed here.
                const float Scale = House->Scale.X / (ShapeWidth * 0.01f);
                const float ExpectedOffset = std::sqrt((ShapeWidth * 0.5f - 90.0f) * (ShapeWidth * 0.5f - 90.0f) + (ShapeDepth * 0.5f - 90.0f) * (ShapeDepth * 0.5f - 90.0f)) * Scale;
                bMatch = bMatch && Same(Item.HouseAnchor, House->HouseAnchor) && Close(Item.Location.Z, 70.0f) && Close(Item.Scale.X, 0.28f * Scale) && Close(Item.Scale.Y, 0.28f * Scale) && Close(L::Distance2D(Item.Location, House->HouseAnchor), ExpectedOffset, 0.01f);
            }
            return bMatch && std::all_of(Counts.begin(), Counts.end(), [](int Value) { return Value == 4; });
        };
        Expect(SupportsMatch(Items), "relocated marsh stilts stay owned by and aligned with their house anchors");
        S.bHouseWhole = false; L::NormalizeHouseMeshes(S, Items);
        Expect(Count(Items, L::ERole::Wall) == S.HouseCount && Count(Items, L::ERole::Stilt) == 4 * S.HouseCount && SupportsMatch(Items), "normalizing whole marsh houses to fallback parts never deletes or detaches their stilts");
        S.HouseCount = 12; S.HouseScale = 1.5f; S.bHouseWhole = true; S = L::Sanitize(S); Items = Build(S);
        Expect(SupportsMatch(Items), "marsh support offsets and thickness scale with their house footprint");
    }

    void TestRoadTerrainContinuity()
    {
        L::FSettings S; S.LandscapeMode = L::ELandscapeMode::Conform; S.LandscapeOffset = 10.0f; S.LandscapeSampleStep = 150.0f; S.SplineSampleStep = 250.0f;
        std::vector<L::FItem> Items{L::PathItem(S, L::ERole::Road, {0.0f, 0.0f, 900.0f}, {1000.0f, 0.0f, 900.0f}, 180.0f, 10.0f, 1, 3.0f)};
        L::SplitTerrainSegments(S, Items);
        Expect(Items.size() == 7 && Items.front().bSplineGenerated && Items.back().bSplineGenerated, "spline roads are subdivided as densely as procedural roads in Landscape mode");
        Items = {L::PathItem(S, L::ERole::Road, {0.0f, 0.0f, 900.0f}, {1000.0f, 0.0f, 900.0f}, 180.0f, 10.0f, 1, 3.0f)};
        L::ProjectTerrain(S, Items, [](float X, float Y, float& Z) { Z = 0.001f * X * X + 0.0001f * Y * Y; return true; });
        Expect(Items.size() >= 8, "curved terrain adaptively subdivides road meshes");
        bool bContinuity = true, bHeight = true;
        for (std::size_t Index = 0; Index < Items.size(); ++Index)
        {
            const L::FItem& Item = Items[Index];
            bHeight = bHeight && Item.bTerrainProjected && Close(Item.SegmentA.Z, 0.001f * Item.SegmentA.X * Item.SegmentA.X + 13.0f, 0.02f) && Close(Item.SegmentB.Z, 0.001f * Item.SegmentB.X * Item.SegmentB.X + 13.0f, 0.02f);
            if (Index > 0) bContinuity = bContinuity && Same(Items[Index - 1].SegmentB, Item.SegmentA);
        }
        Expect(bContinuity && bHeight, "road endpoints share exact terrain heights without stair steps");
        S.LandscapeMode = L::ELandscapeMode::Snap;
        Items = {L::PathItem(S, L::ERole::Road, {0.0f, 0.0f, 900.0f}, {1000.0f, 0.0f, 900.0f}, 180.0f, 10.0f, 1, 3.0f)};
        L::ProjectTerrain(S, Items, [](float X, float Y, float& Z) { Z = 0.1f * X + 0.2f * Y; return true; });
        Expect(Items.size() == 1 && Close(Items[0].Pitch, L::Degrees(std::atan(0.1f))) && Close(Items[0].Roll, L::Degrees(std::atan(-0.2f / std::cos(std::atan(0.1f))))), "Snap roads follow longitudinal and cross slope while houses stay upright");
        S.bRoadMeshCustom = true; S.RoadMeshSize = {400.0f, 200.0f, 20.0f}; S.RoadMeshCenter = {200.0f, 0.0f, 10.0f};
        Items = {L::PathItem(S, L::ERole::Road, {0.0f, 0.0f, 900.0f}, {1000.0f, 0.0f, 900.0f}, 180.0f, 10.0f, 1, 3.0f)};
        L::SplitTerrainSegments(S, Items); L::ProjectTerrain(S, Items, [](float X, float Y, float& Z) { Z = 0.001f * X * X + 0.2f * Y; return true; });
        bool bPivot = true; for (const L::FItem& Item : Items)
        {
            const L::FVector3 Offset = L::RotateItemLocal(L::MeshOffset(S, Item), Item.Pitch, Item.Yaw, Item.Roll);
            bPivot = bPivot && Close(Item.Location.X + Offset.X, (Item.SegmentA.X + Item.SegmentB.X) * 0.5f, 0.01f) && Close(Item.Location.Z + Offset.Z, (Item.SegmentA.Z + Item.SegmentB.Z) * 0.5f, 0.01f);
        }
        Expect(Items.size() >= 8 && bPivot, "curved Landscape and custom road pivot remain aligned after adaptive subdivision");
    }

    bool RayHits(const G::FMesh& Mesh, const G::FPoint& Origin, const G::FPoint& Direction)
    {
        const auto Cross = [](const G::FPoint& A, const G::FPoint& B) { return G::FPoint{A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X}; };
        const auto Sub = [](const G::FPoint& A, const G::FPoint& B) { return G::FPoint{A.X-B.X,A.Y-B.Y,A.Z-B.Z}; };
        const auto Dot = [](const G::FPoint& A, const G::FPoint& B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; };
        for (const G::FFace& Face : Mesh.Faces) for (int Index = 1; Index + 1 < Face.Count; ++Index)
        {
            const G::FPoint& A = Mesh.Vertices[Face.Vertices[0]]; const G::FPoint& B = Mesh.Vertices[Face.Vertices[Index]]; const G::FPoint& C = Mesh.Vertices[Face.Vertices[Index+1]];
            const G::FPoint E1 = Sub(B,A), E2 = Sub(C,A), P = Cross(Direction,E2);
            const float Det = Dot(E1,P); if (std::abs(Det) < 1e-6f) continue;
            const float Inv = 1.0f / Det; const G::FPoint T = Sub(Origin,A); const float U = Dot(T,P)*Inv; if (U < -1e-5f || U > 1.0f+1e-5f) continue;
            const G::FPoint Q = Cross(T,E1); const float V = Dot(Direction,Q)*Inv; if (V < -1e-5f || U+V > 1.0f+1e-5f) continue;
            const float Distance = Dot(E2,Q)*Inv; if (Distance > 1e-5f && Distance < 1000.0f) return true;
        }
        return false;
    }

    void TestArchitectureGeometry()
    {
        Expect(static_cast<int>(G::EMesh::Count) == 68, "68 generated architecture meshes");
        Expect(static_cast<int>(G::EMaterial::Count) == 15, "15 generated materials");
        std::set<std::string> Names;
        for (int Index = 0; Index < static_cast<int>(G::EMesh::Count); ++Index)
        {
            const G::EMesh Type = static_cast<G::EMesh>(Index); const G::FMesh Mesh = G::Build(Type);
            Expect(!Mesh.Vertices.empty() && !Mesh.Faces.empty(), "architecture mesh has geometry");
            Expect(std::any_of(Mesh.Faces.begin(),Mesh.Faces.end(),[Type](const G::FFace& Face) { return Face.Material == G::PrimaryMaterial(Type); }), "architecture primary material is present in the mesh");
            Expect(Names.insert(G::MeshName(Type)).second, "architecture mesh names are unique");
            G::FPoint Min{1e9f,1e9f,1e9f}, Max{-1e9f,-1e9f,-1e9f};
            for (const G::FPoint& P : Mesh.Vertices)
            {
                Expect(std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z), "architecture vertices are finite");
                Min.X = std::min(Min.X,P.X); Min.Y = std::min(Min.Y,P.Y); Min.Z = std::min(Min.Z,P.Z); Max.X = std::max(Max.X,P.X); Max.Y = std::max(Max.Y,P.Y); Max.Z = std::max(Max.Z,P.Z);
            }
            const G::FBounds Bounds = G::Bounds(Type);
            Expect(Close(Bounds.Min.X,Min.X) && Close(Bounds.Min.Y,Min.Y) && Close(Bounds.Min.Z,Min.Z) && Close(Bounds.Max.X,Max.X) && Close(Bounds.Max.Y,Max.Y) && Close(Bounds.Max.Z,Max.Z), "architecture bounds match all vertices");
            for (const G::FFace& Face : Mesh.Faces)
            {
                Expect(Face.Count == 3 || Face.Count == 4, "architecture faces are triangles or quads");
                Expect(Face.Material < G::EMaterial::Count, "architecture face material is valid");
                for (int V = 0; V < Face.Count; ++V) Expect(Face.Vertices[V] >= 0 && Face.Vertices[V] < static_cast<int>(Mesh.Vertices.size()), "architecture face index is valid");
                if (Face.Count >= 3)
                {
                    const G::FPoint& A = Mesh.Vertices[Face.Vertices[0]]; const G::FPoint& B = Mesh.Vertices[Face.Vertices[1]]; const G::FPoint& C = Mesh.Vertices[Face.Vertices[2]];
                    const G::FPoint U{B.X-A.X,B.Y-A.Y,B.Z-A.Z}, V{C.X-A.X,C.Y-A.Y,C.Z-A.Z};
                    const float X = U.Y*V.Z-U.Z*V.Y, Y = U.Z*V.X-U.X*V.Z, Z = U.X*V.Y-U.Y*V.X;
                    Expect(X*X+Y*Y+Z*Z > 1e-8f, "architecture face is nondegenerate");
                }
            }
        }
        for (const G::EMesh Mesh : {G::EMesh::FacadeMedievalGround,G::EMesh::FacadeTimberGround,G::EMesh::FacadeGothicGround,G::EMesh::FacadeSteampunkGround,G::EMesh::FacadeMedievalUpper,G::EMesh::FacadeTimberUpper,G::EMesh::FacadeGothicUpper,G::EMesh::FacadeSteampunkUpper})
            Expect(!RayHits(G::Build(Mesh),{0,0,0},{1,0,0}), "facade has a real center doorway opening");
        for (const G::EMesh Mesh : {G::EMesh::SideMedieval,G::EMesh::SideTimber,G::EMesh::SideGothic,G::EMesh::SideSteampunk})
            Expect(!RayHits(G::Build(Mesh),{0,0,0},{1,0,0}), "side and back walls have real window openings");
        Expect(!RayHits(G::Build(G::EMesh::ShellMedieval),{-100,0,0},{1,0,0}), "house shell frame leaves the interior empty");
        Expect(!RayHits(G::Build(G::EMesh::Floor),{-20,-25,-100},{0,0,1}), "interior floor leaves a stair opening");
        Expect(!RayHits(G::Build(G::EMesh::Partition),{-100,0,0},{1,0,0}), "interior partition has a walkable doorway");
        Expect(!RayHits(G::Build(G::EMesh::Gate),{0,-100,0},{0,1,0}), "city gate has a real passage");
        Expect(!RayHits(G::Build(G::EMesh::TowerWall),{0,0,-35},{1,0,0}), "tower has a real ground doorway");
        Expect(RayHits(G::Build(G::EMesh::TowerWall),{0,0,0},{1,0,0}), "tower doorway stops at a human-scale lintel");
        Expect(!RayHits(G::Build(G::EMesh::Civic),{0,0,0},{1,0,0}), "civic building has a real doorway");
        Expect(!RayHits(G::Build(G::EMesh::Civic),{0,0,33},{1,0,0}), "civic doorway opens through the arch");
        Expect(!RayHits(G::Build(G::EMesh::Gate),{0,-100,35},{0,1,0}), "city gate passage opens through the arch");
        Expect(!RayHits(G::Build(G::EMesh::FacadeGothicGround),{0,0,10},{1,0,0}), "gothic house arch is not a solid wall");
        Expect(!RayHits(G::Build(G::EMesh::Gable),{-100,0,0},{1,0,0}), "gable attic window has a real opening");
        Expect(!RayHits(G::Build(G::EMesh::Shed),{0,0,-35},{1,0,0}), "yard shed has a real doorway");
        Expect(RayHits(G::Build(G::EMesh::Shed),{0,0,35},{1,0,0}), "yard shed doorway has a lintel");
        Expect(G::Bounds(G::EMesh::Shed).Max.Z > 70.0f && G::Bounds(G::EMesh::RoofDormer).Max.Z > 50.0f, "new roof geometry has distinct protruding bounds");
        const auto Normal = [](const G::FMesh& Mesh, const G::FFace& Face)
        {
            const G::FPoint& A = Mesh.Vertices[Face.Vertices[0]]; const G::FPoint& B = Mesh.Vertices[Face.Vertices[1]]; const G::FPoint& C = Mesh.Vertices[Face.Vertices[2]];
            const G::FPoint U{B.X-A.X,B.Y-A.Y,B.Z-A.Z}, V{C.X-A.X,C.Y-A.Y,C.Z-A.Z};
            return G::FPoint{U.Y*V.Z-U.Z*V.Y,U.Z*V.X-U.X*V.Z,U.X*V.Y-U.Y*V.X};
        };
        G::FBuilder Ring; Ring.Ring(0,0,0,10,20,10,G::EMaterial::Stone,8);
        Expect(Normal(Ring.Mesh,Ring.Mesh.Faces[0]).X > 0.0f && Normal(Ring.Mesh,Ring.Mesh.Faces[1]).X < 0.0f && Normal(Ring.Mesh,Ring.Mesh.Faces[2]).Z > 0.0f && Normal(Ring.Mesh,Ring.Mesh.Faces[3]).Z < 0.0f, "fountain and pottery rings have outward winding");
        G::FBuilder Discs; Discs.DiscY(0,0,0,10,G::EMaterial::Wood,8,true); Discs.DiscY(0,0,0,10,G::EMaterial::Wood,8,false);
        Expect(Normal(Discs.Mesh,Discs.Mesh.Faces[0]).Y > 0.0f && Normal(Discs.Mesh,Discs.Mesh.Faces[8]).Y < 0.0f, "log ends and cart wheels have correctly oriented Y caps");
        Expect(G::Bounds(G::EMesh::Stair).Max.Z > 50.0f && G::Bounds(G::EMesh::FacadeGothicGround).Max.X > 50.0f, "architecture bounds include protruding rails and arches");
    }

    void TestArchitectureLayout()
    {
        L::FSettings S; S.HouseCount = 8; S.bTower = false; S.bTrees = false; S.bFences = false; S.bWell = false; S.bVeins = false;
        const std::vector<L::FItem> Village = Build(S);
        Expect(Count(Village,L::ERole::Facade) == 8 && Count(Village,L::ERole::SideWall) == 24 && Count(Village,L::ERole::Gable) == 16, "village has separate front, side, back and gable geometry");
        Expect(Count(Village,L::ERole::Foundation) == 8 && Count(Village,L::ERole::InteriorCeiling) == 8 && Count(Village,L::ERole::Table) == 8 && Count(Village,L::ERole::Chair) == 16 && Count(Village,L::ERole::Hearth) == 8, "default village houses have interiors and furniture");
        Expect(Count(Village,L::ERole::Paving) == 8 && Count(Village,L::ERole::Lantern) > 0 && Count(Village,L::ERole::Bench) > 0 && Count(Village,L::ERole::Sign) > 0 && Count(Village,L::ERole::Awning) > 0, "default village includes street dressing");
        bool bStyle = false; for (const L::FItem& Item : Village) if (Item.HouseIndex >= 0) { bStyle = bStyle || Item.Architecture == L::EArchitectureStyle::TimberFrame; Expect(Item.Architecture != L::EArchitectureStyle::Auto, "house items carry resolved architecture"); }
        Expect(bStyle, "automatic village architecture includes timber-frame houses");
        S.bInteriors = false; const std::vector<L::FItem> NoInterior = Build(S);
        Expect(Count(NoInterior,L::ERole::InteriorFloor) == 0 && Count(NoInterior,L::ERole::InteriorCeiling) == 0 && Count(NoInterior,L::ERole::Stair) == 0 && Count(NoInterior,L::ERole::Table) == 0 && Count(NoInterior,L::ERole::Chair) == 0 && Count(NoInterior,L::ERole::Hearth) == 0, "interior switch removes floors and furniture");
        Expect(Count(NoInterior,L::ERole::Facade) == 8 && Count(NoInterior,L::ERole::Foundation) == 8, "interior switch preserves exterior architecture and foundation");
        S.bInteriors = true; S.bStreetDetails = false; const std::vector<L::FItem> NoStreet = Build(S);
        Expect(Count(NoStreet,L::ERole::Paving) == 0 && Count(NoStreet,L::ERole::Lantern) == 0 && Count(NoStreet,L::ERole::Bench) == 0 && Count(NoStreet,L::ERole::Sign) == 0 && Count(NoStreet,L::ERole::Awning) == 0 && Count(NoStreet,L::ERole::Banner) == 0 && Count(NoStreet,L::ERole::Crate) == 8, "street switch is independent of exterior props");
        S.bProps = false; const std::vector<L::FItem> NoProps = Build(S);
        Expect(Count(NoProps,L::ERole::Table) == 0 && Count(NoProps,L::ERole::Chair) == 0 && Count(NoProps,L::ERole::Hearth) == 0 && Count(NoProps,L::ERole::InteriorCeiling) == 8, "props switch removes furniture but retains interior structure");
        S = {}; S.Format = L::EFormat::CityGrid; S.HouseCount = 1; S.CityFloors = 3; S.ArchitectureStyle = L::EArchitectureStyle::Gothic; S.bTower = false;
        const std::vector<L::FItem> City = Build(S);
        Expect(Count(City,L::ERole::Facade) == 1 && Count(City,L::ERole::FacadeUpper) == 2 && Count(City,L::ERole::SideWall) == 9, "city has one facade per floor and real side/back walls");
        Expect(Count(City,L::ERole::InteriorFloor) == 2 && Count(City,L::ERole::Stair) == 2 && Count(City,L::ERole::Partition) == 2 && Count(City,L::ERole::Bed) == 2 && Count(City,L::ERole::Balcony) == 1, "city floors are connected and furnished with balconies");
        for (const L::FItem& Item : City) if (Item.HouseIndex >= 0) Expect(Item.Architecture == L::EArchitectureStyle::Gothic, "explicit architecture style applies to every house part");
        const auto Door = std::find_if(City.begin(),City.end(),[](const L::FItem& Item) { return Item.Role == L::ERole::Door && Item.HouseIndex >= 0; });
        const auto Wall = std::find_if(City.begin(),City.end(),[](const L::FItem& Item) { return Item.Role == L::ERole::Wall && Item.HouseIndex >= 0; });
        Expect(Door != City.end() && Wall != City.end() && Close(Door->Scale.Z,3.0f) && Close(Door->Yaw-Wall->Yaw,80.0f,0.01f), "door is open at an angle to the house facade");
        S.bProps = false; const std::vector<L::FItem> NoCityProps = Build(S);
        Expect(Count(NoCityProps,L::ERole::Partition) == 2 && Count(NoCityProps,L::ERole::Stair) == 2 && Count(NoCityProps,L::ERole::Bed) == 0, "interior partitions and stairs are structural and independent of props");
        S.bProps = true;
        S.bHouseWhole = true; const std::vector<L::FItem> Whole = Build(S);
        Expect(Count(Whole,L::ERole::House) == 1 && Count(Whole,L::ERole::Facade) == 0 && Count(Whole,L::ERole::InteriorFloor) == 0, "whole house override remains authoritative");
        S.bHouseWhole = false; S.bWallMeshCustom = true; const std::vector<L::FItem> CustomWall = Build(S);
        Expect(Count(CustomWall,L::ERole::Wall) == 1 && Count(CustomWall,L::ERole::Facade) == 0 && Count(CustomWall,L::ERole::SideWall) == 0, "custom wall mesh replaces generated facade and side panels");
        S.ArchitectureStyle = static_cast<L::EArchitectureStyle>(255); Expect(L::Sanitize(S).ArchitectureStyle == L::EArchitectureStyle::Auto, "invalid architecture style falls back to auto");
    }

    bool YardRole(L::ERole Role)
    {
        return Role == L::ERole::Shed || Role == L::ERole::YardFence || Role == L::ERole::Planter || Role == L::ERole::Garden || Role == L::ERole::WoodPile || Role == L::ERole::Cart || Role == L::ERole::MarketGoods || Role == L::ERole::HayBale || Role == L::ERole::Sack;
    }

    bool PublicRole(L::ERole Role)
    {
        return Role == L::ERole::StreetCurb || Role == L::ERole::StreetPaving || Role == L::ERole::StreetLantern || Role == L::ERole::StreetBench || Role == L::ERole::Fountain || Role == L::ERole::Bollard || Role == L::ERole::NoticeBoard || Role == L::ERole::Planter;
    }

    int YardCount(const std::vector<L::FItem>& Items)
    {
        return static_cast<int>(std::count_if(Items.begin(), Items.end(), [](const L::FItem& Item) { return Item.HouseIndex >= 0 && YardRole(Item.Role); }));
    }

    int PublicCount(const std::vector<L::FItem>& Items)
    {
        return static_cast<int>(std::count_if(Items.begin(), Items.end(), [](const L::FItem& Item) { return Item.HouseIndex < 0 && PublicRole(Item.Role); }));
    }

    int InteriorClutter(const std::vector<L::FItem>& Items)
    {
        return static_cast<int>(std::count_if(Items.begin(), Items.end(), [](const L::FItem& Item)
        {
            if (Item.HouseIndex < 0) return false;
            if (Item.Role == L::ERole::Shelf || Item.Role == L::ERole::Rug || Item.Role == L::ERole::Pottery) return true;
            if (Item.Role != L::ERole::Sack || Item.bYardDressing) return false;
            const L::FVector3 Local = L::RotateLocal(L::Subtract(Item.Location, Item.HouseAnchor), -Item.Yaw);
            return std::abs(Local.X) < 310.0f && std::abs(Local.Y) < 205.0f;
        }));
    }

    int RoofDetails(const std::vector<L::FItem>& Items)
    {
        return Count(Items, L::ERole::RoofDormer) + Count(Items, L::ERole::RoofVent);
    }

    void TestDressing()
    {
        L::FSettings S; S.HouseCount = 8;
        const std::vector<L::FItem> Base = Build(S);
        Expect(YardCount(Base) > 15 && PublicCount(Base) > 10 && InteriorClutter(Base) >= 24 && RoofDetails(Base) >= 8 && Count(Base,L::ERole::WallTorch) == 8, "default settlement fills yards, public space, interiors and roofs");
        Expect(Count(Base,L::ERole::Fountain) > 0 && Count(Base,L::ERole::StreetCurb) > 0 && Count(Base,L::ERole::StreetPaving) > 0 && Count(Base,L::ERole::StreetLantern) > 0 && Count(Base,L::ERole::StreetBench) > 0, "default public furniture includes a fountain, curbs, paving, lamps and benches");
        Expect(Count(Base,L::ERole::YardFence) > 0, "default village includes yard fencing in available space");
        Expect(Same(Base, Build(S)), "dressing is deterministic");
        S.SettlementDensity = 0.0f; S.DetailDensity = 0.0f;
        const std::vector<L::FItem> Empty = Build(S);
        Expect(YardCount(Empty) == 0 && PublicCount(Empty) == 0 && InteriorClutter(Empty) == 0 && RoofDetails(Empty) == 0 && Count(Empty,L::ERole::WallTorch) == 0, "zero densities disable only added dressing");
        Expect(Count(Empty,L::ERole::Paving) == 8 && Count(Empty,L::ERole::Table) == 8 && Count(Empty,L::ERole::Roof) == 16, "zero densities preserve baseline house details and roofs");
        S.SettlementDensity = 0.5f; S.DetailDensity = 0.5f; const std::vector<L::FItem> Low = Build(S);
        S.SettlementDensity = 1.5f; S.DetailDensity = 1.5f; const std::vector<L::FItem> High = Build(S);
        S.SettlementDensity = 2.0f; S.DetailDensity = 2.0f; const std::vector<L::FItem> Max = Build(S);
        Expect(YardCount(Low) < YardCount(Base) && YardCount(Base) < YardCount(High) && YardCount(High) < YardCount(Max), "yard density is monotonic");
        Expect(PublicCount(Low) < PublicCount(Base) && PublicCount(Base) < PublicCount(High) && PublicCount(High) < PublicCount(Max), "public density is monotonic");
        Expect(InteriorClutter(Low) < InteriorClutter(Base) && InteriorClutter(Base) < InteriorClutter(High) && InteriorClutter(High) < InteriorClutter(Max), "interior detail density is monotonic");
        Expect(RoofDetails(Low) < RoofDetails(Base) && RoofDetails(Base) < RoofDetails(High) && RoofDetails(High) < RoofDetails(Max), "roof detail density is monotonic");
        S = {}; S.bCourtyards = false; const std::vector<L::FItem> NoYards = Build(S);
        Expect(YardCount(NoYards) == 0 && PublicCount(NoYards) > 0 && InteriorClutter(NoYards) > 0, "courtyard switch is independent of public and interior details");
        S = {}; S.bStreetFurniture = false; const std::vector<L::FItem> NoPublic = Build(S);
        Expect(PublicCount(NoPublic) == 0 && YardCount(NoPublic) > 0 && Count(NoPublic,L::ERole::Paving) == 36, "public switch is independent of house street details and yards");
        S = {}; S.bInteriorClutter = false; const std::vector<L::FItem> NoClutter = Build(S);
        Expect(InteriorClutter(NoClutter) == 0 && RoofDetails(NoClutter) > 0 && Count(NoClutter,L::ERole::Table) == 36, "interior clutter switch preserves baseline furniture");
        S = {}; S.bRoofDetails = false; const std::vector<L::FItem> NoRoof = Build(S);
        Expect(RoofDetails(NoRoof) == 0 && Count(NoRoof,L::ERole::WallTorch) > 0 && Count(NoRoof,L::ERole::Roof) == 72, "roof switch preserves baseline roofs and facade torches");
        S = {}; S.bFences = false; const std::vector<L::FItem> NoFences = Build(S);
        Expect(Count(NoFences,L::ERole::YardFence) == 0 && YardCount(NoFences) > 0, "fence switch suppresses yard fences without suppressing yards");
        S = {}; S.bFenceWhole = true; S.SettlementDensity = 2.0f; const std::vector<L::FItem> CustomFences = Build(S);
        Expect(Count(CustomFences,L::ERole::YardFence) > 0, "custom fence mesh is reused for yard fencing");
        for (const L::FItem& Fence : CustomFences) if (Fence.Role == L::ERole::YardFence) Expect(Close(Fence.Scale.X,Fence.Scale.Y) && Close(Fence.Scale.Y,Fence.Scale.Z) && Close(Fence.Location.Z,Fence.HouseAnchor.Z), "custom yard fences preserve uniform scale and ground pivot");
        S = {}; S.bProps = false; const std::vector<L::FItem> NoProps = Build(S);
        Expect(Count(NoProps,L::ERole::Planter) == 0 && Count(NoProps,L::ERole::Garden) == 0 && Count(NoProps,L::ERole::StreetBench) == 0 && Count(NoProps,L::ERole::Fountain) == 0 && InteriorClutter(NoProps) == 0 && Count(NoProps,L::ERole::Shed) > 0 && Count(NoProps,L::ERole::StreetLantern) > 0, "props switch removes movable dressing but keeps sheds and lights");
        S = {}; S.bDetails = false; const std::vector<L::FItem> NoDetails = Build(S);
        Expect(RoofDetails(NoDetails) == 0 && Count(NoDetails,L::ERole::WallTorch) == 0 && Count(NoDetails,L::ERole::StreetLantern) == 0 && Count(NoDetails,L::ERole::Bollard) == 0 && Count(NoDetails,L::ERole::StreetCurb) == 0 && Count(NoDetails,L::ERole::StreetBench) > 0, "details switch suppresses architectural dressing but not public benches");
        S = {}; S.bHouseWhole = true; const std::vector<L::FItem> Whole = Build(S);
        Expect(YardCount(Whole) == 0 && RoofDetails(Whole) == 0 && InteriorClutter(Whole) == 0 && Count(Whole,L::ERole::WallTorch) == 0 && PublicCount(Whole) > 0, "whole house meshes retain priority while public dressing remains");
        S = {}; S.bRoofMeshCustom = true; const std::vector<L::FItem> Roof = Build(S);
        Expect(RoofDetails(Roof) == 0 && InteriorClutter(Roof) > 0 && Count(Roof,L::ERole::WallTorch) > 0, "custom roof panels suppress generated roof dressing");
        S = {}; S.bHouseRoofWhole = true; Expect(RoofDetails(Build(S)) == 0, "whole roof suppresses generated roof dressing");
        S = {}; S.bHouseFloorWhole = true; const std::vector<L::FItem> Modular = Build(S);
        Expect(YardCount(Modular) == 0 && InteriorClutter(Modular) == 0 && RoofDetails(Modular) > 0, "custom floors suppress unknown yard footprints and interiors but allow generated roofs");
        S = {}; S.bRoads = false; const std::vector<L::FItem> NoRoads = Build(S);
        Expect(PublicCount(NoRoads) == 0 && YardCount(NoRoads) > 0, "public dressing requires roads while yards remain available");
        S = {}; S.bWater = false; Expect(Count(Build(S),L::ERole::Fountain) == 0, "water switch suppresses plaza fountains");
        S = {}; S.Format = L::EFormat::VillageMarsh; const std::vector<L::FItem> Marsh = Build(S);
        Expect(YardCount(Marsh) > 0 && Count(Marsh,L::ERole::YardDeck) > 0 && Count(Marsh,L::ERole::YardSupport) > 0, "marsh yards use raised decks instead of floating in water");
        for (const L::FItem& Deck : Marsh) if (Deck.Role == L::ERole::YardDeck) for (const L::FItem& Boardwalk : Marsh) if (Boardwalk.Role == L::ERole::Boardwalk)
        {
            L::FVector3 A, B;
            if (L::ItemSegment(Boardwalk,A,B)) Expect(L::ClosestSegment(Deck.Location,A,B).Distance >= L::ItemWidth(Boardwalk)*0.5f + std::max(Deck.Scale.X,Deck.Scale.Y)*50.0f, "marsh yard decks keep existing boardwalks clear");
        }
        S.bRoads = false; Expect(YardCount(Build(S)) == 0, "marsh yards require boardwalk support");

        S = {}; S.HouseCount = 8;
        const std::vector<L::FRoadGeometry> Roads = L::CollectRoads(S, Base);
        for (const L::FItem& Item : Base)
        {
            if (Item.HouseIndex >= 0 && YardRole(Item.Role))
            {
                const auto Primary = std::find_if(Base.begin(), Base.end(), [&](const L::FItem& Candidate) { return Candidate.HouseIndex == Item.HouseIndex && L::IsPrimaryHouse(Candidate.Role); });
                Expect(Primary != Base.end(), "yard item has a primary house");
                if (Primary == Base.end()) continue;
                const L::FVector3 Local = L::RotateLocal(L::Subtract(Item.Location, Primary->HouseAnchor), -Primary->Yaw);
                Expect(std::abs(Local.X) > L::HouseFront(*Primary) * 0.5f + 15.0f || std::abs(Local.Y) > L::HouseSide(*Primary) * 0.5f + 15.0f, "yard item stays outside its house footprint");
                Expect(Item.District == Primary->District && Item.Architecture == Primary->Architecture && Same(Item.HouseAnchor, Primary->HouseAnchor), "yard metadata follows its house");
                const L::FRoadMatch Road = L::ClosestRoad(S, Roads, Item.Location, Item.HouseIndex);
                if (Road.Closest.Segment >= 0) Expect(Road.Closest.Distance >= Road.Width * 0.5f + 20.0f, "yard item keeps the road clear");
            }
            if (Item.HouseIndex < 0 && PublicRole(Item.Role))
            {
                const L::FRoadMatch Road = L::ClosestRoad(S, Roads, Item.Location, -1);
                if (Road.Closest.Segment >= 0) Expect(Road.Closest.Distance >= Road.Width * 0.5f + 15.0f, "public furniture keeps the drivable lane clear");
            }
        }
        S.bUseStreetSplines = true; S.bReplaceProceduralRoads = true; S.HouseCount = 0; S.bTrees = false; S.bTower = false; S.bWell = false; S.bVeins = false;
        S.Streets.push_back({{{-3000.0f,0.0f,500.0f},{3000.0f,0.0f,500.0f}},false});
        std::vector<L::FItem> Spline = Build(S);
        Expect(PublicCount(Spline) > 0, "public dressing follows explicit spline roads");
        for (const L::FItem& Item : Spline) if (Item.HouseIndex < 0 && PublicRole(Item.Role))
        {
            Expect(std::abs(Item.Location.Y) >= S.StreetWidth * 0.5f + 15.0f, "spline furniture stays outside the road");
            if (Item.bDressingFromSpline) Expect(!Item.bSplineGenerated && Close(Item.Location.Z,500.0f + Item.SplineOffset), "spline furniture retains raw height without landscape and separate metadata");
        }
        Expect(std::any_of(Spline.begin(), Spline.end(), [](const L::FItem& Item) { return Item.bDressingFromSpline; }), "explicit roads create terrain-aware roadside dressing");
        S.SettlementDensity = 2.0f; S.Streets = {{{{-150.0f,3000.0f,0.0f},{150.0f,3000.0f,0.0f}},false}};
        Expect(Count(Build(S),L::ERole::StreetCurb) == 1, "short roads do not overlap dense curb samples");
        S.Streets = {{{{-3000.0f,0.0f,500.0f},{3000.0f,0.0f,500.0f}},false}};
        S.SettlementDensity = 1.0f;
        S.LandscapeMode = L::ELandscapeMode::Snap; S.LandscapeOffset = 25.0f;
        L::ProjectTerrain(S,Spline,[](float,float,float& Z) { Z=100.0f; return true; });
        for (const L::FItem& Item : Spline) if (Item.bDressingFromSpline) Expect(Item.bTerrainProjected && Close(Item.Location.Z,125.0f + Item.SplineOffset), "spline furniture ignores raw spline Z when projected onto landscape");
        S = {}; S.HouseCount = 8; S.LandscapeMode = L::ELandscapeMode::Conform;
        std::vector<L::FItem> Terrain = Build(S);
        L::ProjectTerrain(S, Terrain, [](float, float, float& Z) { Z = 100.0f; return true; });
        for (const L::FItem& Item : Terrain) if (Item.HouseIndex >= 0 && YardRole(Item.Role)) Expect(Item.bTerrainProjected && Close(Item.HouseAnchor.Z, 100.0f) && Item.Location.Z >= 100.0f, "yard items project with their house anchor");
        S.LandscapeMode = L::ELandscapeMode::Snap; Terrain = Build(S);
        for (const L::FItem& Item : Terrain) if (Item.bDressingFromPlaza) Expect(Item.HouseIndex < 0 && Same(Item.DressingAnchor, {0.0f,0.0f,4.0f}), "plaza furniture records the plaza anchor without using a house index");
        L::ProjectTerrain(S,Terrain,[](float X,float,float& Z) { Z = X * 0.25f; return true; });
        for (const L::FItem& Item : Terrain) if (Item.bDressingFromPlaza)
        {
            Expect(Item.bTerrainProjected && Close(Item.DressingAnchor.Z, 4.0f), "plaza furniture projects from the plaza center on a slope");
        }
        for (const L::FItem& Item : Terrain) if (Item.bYardDressing)
        {
            Expect(Item.bTerrainProjected && Close(Item.HouseAnchor.Z, std::round(Item.HouseAnchor.X * 20.0f) / 20.0f * 0.25f), "yard anchor preserves the house terrain height");
            if (Item.Role == L::ERole::Shed) Expect(Close(Item.Location.Z, std::round(Item.Location.X * 20.0f) / 20.0f * 0.25f + Item.Scale.Z * 50.0f), "yard shed follows local terrain height in Snap mode");
        }
        S = {}; S.Format = L::EFormat::CityGrid; S.HouseCount = 3; S.DetailDensity = 2.0f; const std::vector<L::FItem> City = Build(S);
        for (const L::FItem& Item : City) if (Item.HouseIndex >= 0 && !Item.bYardDressing && (Item.Role == L::ERole::Pottery || Item.Role == L::ERole::Sack))
        {
            const L::FVector3 Local = L::RotateLocal(L::Subtract(Item.Location, Item.HouseAnchor), -Item.Yaw);
            if (Item.Role == L::ERole::Pottery) Expect(Local.X + Item.Scale.X * 50.0f < -152.0f, "pottery is clear of the stairs");
            if (Item.Role == L::ERole::Sack && Local.Y > 0.0f) Expect(Local.Y - Item.Scale.Y * 50.0f > 100.0f, "interior sacks do not overlap upper floor chairs");
            if (Item.Role == L::ERole::Sack && Local.Y < 0.0f) Expect(Local.Y + Item.Scale.Y * 50.0f < -90.0f, "interior sacks stay away from the doorway");
        }
        S.SettlementDensity = std::numeric_limits<float>::quiet_NaN(); S.DetailDensity = std::numeric_limits<float>::infinity();
        const L::FSettings Safe = L::Sanitize(S); Expect(Close(Safe.SettlementDensity,1.0f) && Close(Safe.DetailDensity,1.0f), "nonfinite density falls back to balanced defaults");
        S.SettlementDensity = -5.0f; S.DetailDensity = 20.0f; const L::FSettings Clamped = L::Sanitize(S); Expect(Close(Clamped.SettlementDensity,0.0f) && Close(Clamped.DetailDensity,2.0f), "density clamps to zero and two");
    }

    std::vector<std::pair<int,L::ERole>> YardSignature(const std::vector<L::FItem>& Items)
    {
        std::vector<std::pair<int,L::ERole>> Signature;
        for (const L::FItem& Item : Items) if (Item.bYardDressing && YardRole(Item.Role)) Signature.push_back({Item.HouseIndex,Item.Role});
        return Signature;
    }

    void TestDressingDiversityAndDistribution()
    {
        L::FSettings S; S.bRoads = false; S.bTrees = false; S.bFences = false; S.bTower = false; S.bWell = false; S.bVeins = false; S.bStreetFurniture = false; S.LayoutJitter = 0.0f; S.SettlementDensity = 2.0f;
        const std::vector<L::FItem> SeedA = Build(S); S.Seed = 1338; const std::vector<L::FItem> SeedB = Build(S);
        Expect(YardCount(SeedA) == YardCount(SeedB) && YardSignature(SeedA) != YardSignature(SeedB), "seed varies secondary yard props without changing the item count when plots are fixed");
        bool bYawChanged = false;
        for (const L::FItem& A : SeedA) if (A.bYardDressing && (A.Role == L::ERole::Planter || A.Role == L::ERole::HayBale || A.Role == L::ERole::Sack))
            for (const L::FItem& B : SeedB) if (B.bYardDressing && B.HouseIndex == A.HouseIndex && B.Role == A.Role && Same(A.Location,B.Location) && !Close(A.Yaw,B.Yaw)) bYawChanged = true;
        Expect(bYawChanged, "seed varies the orientation of square yard props with fixed plots");

        S = {}; S.bRoads = false; S.bStreetFurniture = false; S.bFences = false; S.bProps = false; S.SettlementDensity = 0.1f;
        L::FItem House; House.Role = L::ERole::House; House.HouseIndex = 0; House.Scale = {6.4f, 4.6f, 2.9f}; // 640 x 460 footprint in scene units
        L::FItem Blocker; Blocker.Role = L::ERole::Crate; Blocker.Location = {-460.0f,0.0f,0.0f}; Blocker.Scale = {0.6f,0.6f,0.6f};
        std::vector<L::FItem> Manual{House,Blocker}; L::BuildDressing(S,Manual);
        const auto Shed = std::find_if(Manual.begin(),Manual.end(),[](const L::FItem& Item) { return Item.Role == L::ERole::Shed; });
        Expect(Shed != Manual.end(), "a blocked rear yard candidate tries the adjacent free space");
        if (Shed != Manual.end())
        {
            Expect(Close(Shed->Location.X,-544.0f) && Close(std::abs(Shed->Location.Y),224.0f), "rear yard fallback stays behind the house and mirrors the blocked position");
            Expect(!L::DressingHits(L::DressingShape(Blocker),Shed->Location,80.0f) && !L::DressingHits(L::DressingShape(House),Shed->Location,0.0f), "rear yard fallback clears both blocker and house");
            Expect(Close(Shed->Yaw,180.0f), "shed doorway faces away from its house");
        }
        L::FItem Left = Blocker, Right = Blocker; Left.Location.Y = -224.0f; Right.Location.Y = 224.0f;
        Manual = {House,Blocker,Left,Right}; L::BuildDressing(S,Manual);
        Expect(Count(Manual,L::ERole::Shed) == 0, "yard fallback does not force an item into occupied alternatives");

        S.bFences = true; Blocker.Location = {-65.0f,405.0f,0.0f}; Manual = {House,Blocker}; L::BuildDressing(S,Manual);
        const auto Fence = std::find_if(Manual.begin(),Manual.end(),[](const L::FItem& Item) { return Item.Role == L::ERole::YardFence; });
        Expect(Fence != Manual.end(), "a blocked yard fence tries the opposite side");
        if (Fence != Manual.end()) Expect(Close(Fence->Location.X,-104.0f) && Close(Fence->Location.Y,-510.0f) && !L::DressingHits(L::DressingShape(Blocker),Fence->Location,62.5f), "yard fence fallback preserves the footprint and clears the blocker");

        const std::vector<float> Low = L::DressingRoadSamples(10000.0f,0.5f), Balanced = L::DressingRoadSamples(10000.0f,1.0f), High = L::DressingRoadSamples(10000.0f,1.5f), Max = L::DressingRoadSamples(10000.0f,2.0f);
        Expect(Low.size() < Balanced.size() && Balanced.size() < High.size() && High.size() < Max.size(), "road sample tiers strictly increase density");
        for (const float Sample : Low) Expect(std::find(Balanced.begin(),Balanced.end(),Sample) != Balanced.end(), "balanced road density retains all low-density samples");
        for (const float Sample : Balanced) Expect(std::find(High.begin(),High.end(),Sample) != High.end(), "high road density retains all balanced samples");
        for (const float Sample : High) Expect(std::find(Max.begin(),Max.end(),Sample) != Max.end(), "maximum road density retains all high-density samples");
        for (std::size_t A = 0; A < Max.size(); ++A) for (std::size_t B = A + 1; B < Max.size(); ++B) Expect(std::abs(Max[A]-Max[B])*10000.0f >= 155.0f, "dense road samples remain separated");
        Expect(L::DressingRoadSamples(300.0f,2.0f).size() == 1, "short road samples are deduplicated at maximum density");
        Expect(L::DressingRoadSamples(std::numeric_limits<float>::quiet_NaN(),2.0f).empty() && L::DressingRoadSamples(std::numeric_limits<float>::infinity(),2.0f).empty(), "invalid road lengths cannot generate samples");
        const std::vector<float> LongLow = L::DressingRoadSamples(66000.0f,0.5f), LongBalanced = L::DressingRoadSamples(66000.0f,1.0f), LongHigh = L::DressingRoadSamples(66000.0f,1.5f), LongMax = L::DressingRoadSamples(66000.0f,2.0f);
        Expect(LongLow.size() < LongBalanced.size() && LongBalanced.size() < LongHigh.size() && LongHigh.size() < LongMax.size(), "long road fine partitions still increase density");
        for (const float Sample : LongLow) Expect(std::find(LongBalanced.begin(),LongBalanced.end(),Sample) != LongBalanced.end(), "long road low samples survive balanced density");
        for (const float Sample : LongBalanced) Expect(std::find(LongHigh.begin(),LongHigh.end(),Sample) != LongHigh.end(), "long road balanced samples survive the finer partition");
        for (const float Sample : LongHigh) Expect(std::find(LongMax.begin(),LongMax.end(),Sample) != LongMax.end(), "long road high samples survive maximum density");
        for (std::size_t A = 0; A < LongMax.size(); ++A) for (std::size_t B = A + 1; B < LongMax.size(); ++B) Expect(std::abs(LongMax[A]-LongMax[B])*66000.0f >= 155.0f, "fine long road samples remain separated from coarse samples");

        S = {}; S.bUseStreetSplines = true; S.bReplaceProceduralRoads = true; S.HouseCount = 0; S.bTrees = false; S.bTower = false; S.bWell = false; S.bVeins = false; S.bFences = false; S.bProps = false; S.SettlementDensity = 0.5f;
        for (int I = 0; I < 10; ++I) { const float Y = 4000.0f + 1600.0f * static_cast<float>(I); S.Streets.push_back({{{-12000.0f,Y,0.0f},{12000.0f,Y,0.0f}},false}); }
        const std::vector<L::FItem> Roads = Build(S);
        for (int I = 0; I < 10; ++I)
        {
            const float Y = 4000.0f + 1600.0f * static_cast<float>(I);
            int RoadItems = 0;
            for (const L::FItem& Item : Roads) if (Item.bDressingFromSpline && std::abs(Item.Location.Y-Y) < 300.0f)
            {
                ++RoadItems;
                Expect(Item.HouseIndex < 0 && !Item.bSplineGenerated, "distributed spline furniture preserves its public metadata");
            }
            Expect(RoadItems >= 8 && RoadItems <= 16, "a limited roadside budget is distributed across all parallel splines");
        }

        S = {}; S.Format = L::EFormat::CityWaltConcentric; S.HouseCount = 0; S.bGround = false; S.bTrees = false; S.bFences = false; S.bTower = false; S.bWell = false; S.bVeins = false; S.bProps = false; S.bCityWalls = false; S.bCityLandmarks = false; S.bWater = false; S.bCourtyards = false; S.SettlementDensity = 0.5f;
        const std::vector<L::FItem> City = Build(S);
        Expect(L::CollectRoads(S,City).size() > 100, "large city procedural network exercises the road budget");
        int Quadrants[4] = {};
        for (const L::FItem& Item : City) if (!Item.bDressingFromPlaza && (Item.Role == L::ERole::StreetCurb || Item.Role == L::ERole::StreetPaving || Item.Role == L::ERole::StreetLantern || Item.Role == L::ERole::Bollard) && std::abs(Item.Location.X) > 1000.0f && std::abs(Item.Location.Y) > 1000.0f)
            ++Quadrants[(Item.Location.X >= 0.0f ? 1 : 0) + (Item.Location.Y >= 0.0f ? 2 : 0)];
        for (int Count : Quadrants) Expect(Count > 0, "large city roadside dressing reaches all four quadrants within a limited budget");

        S = {}; S.bCourtyards = false; const std::vector<L::FItem> Ring = Build(S);
        const auto Plaza = std::find_if(Ring.begin(),Ring.end(),[](const L::FItem& Item) { return Item.Role == L::ERole::Plaza; });
        Expect(Plaza != Ring.end(), "plaza is present for roadside clearance regression");
        if (Plaza != Ring.end()) for (const L::FItem& Item : Ring) if (Item.HouseIndex < 0 && PublicRole(Item.Role) && !Item.bDressingFromPlaza)
            Expect(L::Distance2D(Item.Location,Plaza->Location) >= std::max(Plaza->Scale.X,Plaza->Scale.Y)*50.0f, "roadside dressing stays outside plazas reserved for public furniture");
    }

    void TestSanitizeAndExtremeValues()
    {
        L::FSettings S;
        S.Format = static_cast<L::EFormat>(255);
        S.HouseCount = 500;
        S.TreeCount = -8;
        S.Radius = std::numeric_limits<float>::quiet_NaN();
        S.HouseScale = std::numeric_limits<float>::infinity();
        S.DistrictCount = 99;
        S.CityFloors = 100;
        S.StreetWidth = -10.0f;
        S.LandscapeOffset = std::numeric_limits<float>::infinity(); S.LandscapeSampleStep = -1.0f; S.MaxSlopeDegrees = 100.0f; S.SplineSampleStep = 10000.0f; S.StreamWidth = -1.0f;
        const L::FSettings Safe = L::Sanitize(S);
        Expect(Safe.Format == L::EFormat::VillageRing, "invalid format falls back");
        Expect(Safe.HouseCount == 160 && Safe.TreeCount == 0, "count clamps");
        Expect(Close(Safe.Radius, 8100.0f) && Close(Safe.HouseScale, 1.0f), "non-finite input fallback");
        Expect(Safe.DistrictCount == 8 && Safe.CityFloors == 8 && Close(Safe.StreetWidth, 80.0f), "district floor and street clamps");
        Expect(Close(Safe.LandscapeOffset, 0.0f) && Close(Safe.LandscapeSampleStep, 25.0f) && Close(Safe.MaxSlopeDegrees, 60.0f) && Close(Safe.SplineSampleStep, 2000.0f) && Close(Safe.StreamWidth, 50.0f), "environment parameters clamp to safe limits");
        Expect(Close(L::FitScale(0.5f, 100.0f, true), 1.0f) && Close(L::FitScale(0.5f, 100.0f, false), 0.25f), "realistic scale has a minimum while legacy mode can shrink");
        Expect(AllFinite(Build(S)), "extreme input remains finite");
        S = {};
        S.Format = L::EFormat::CityCapital;
        S.HouseCount = 160;
        S.Radius = 1000.0f;
        S.CityFloors = 8;
        S.HouseScale = 2.0f;
        const std::vector<L::FItem> Dense = Build(S);
        Expect(Houses(Dense) == 160 && AllFinite(Dense), "dense city remains finite");
        S.HouseCount = 0;
        S.TreeCount = 0;
        Expect(Houses(Build(S)) == 0, "zero houses");
        S.Format = L::EFormat::CityIslands;
        S.HouseCount = 1;
        Expect(Houses(Build(S)) == 1 && AllFinite(Build(S)), "single house island");
    }
}

int main()
{
    TestFormats();
    TestDefaultRing();
    TestSeedAndScales();
    TestFeaturesAndWholeMeshes();
    TestInfrastructure();
    TestFloorsAndDistricts();
    TestCanonicalInfrastructure();
    TestCanonicalSwitchesAndWholeMeshes();
    TestJitterRolesAndDenseFormats();
    TestLargeCities();
    TestEnvironmentSplines();
    TestTerrainProjectionAndDeformation();
    TestDistrictMeshesAndHistoricalLayout();
    TestWallAndRoadModules();
    TestDistrictStreetFrontage();
    TestHouseSeparation();
    TestAdaptivePlotsAndSupports();
    TestRoadTerrainContinuity();
    TestArchitectureGeometry();
    TestArchitectureLayout();
    TestDressing();
    TestDressingDiversityAndDistribution();
    TestSanitizeAndExtremeValues();
    std::cout << Assertions << " assertions, " << Failures << " failures\n";
    return Failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
