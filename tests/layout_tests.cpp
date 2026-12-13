#include "MedievalVillageLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace L = MedievalVillage::Layout;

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
            A.Seed == B.Seed && A.District == B.District;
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
        {L::EFormat::VillageRing, "VillageRing", 8, 0, 1},
        {L::EFormat::VillageStation, "VillageStation", 8, 0, 1},
        {L::EFormat::VillageClearing, "VillageClearing", 10, 0, 1},
        {L::EFormat::VillageRiver, "VillageRiver", 10, 0, 1},
        {L::EFormat::VillageMarsh, "VillageMarsh", 12, 0, 1},
        {L::EFormat::VillageHill, "VillageHill", 6, 0, 1},
        {L::EFormat::TownGrid, "TownGrid", 24, 2, 2},
        {L::EFormat::TownFort, "TownFort", 24, 2, 2},
        {L::EFormat::TownMarket, "TownMarket", 24, 2, 2},
        {L::EFormat::TownIndustrial, "TownIndustrial", 28, 2, 2},
        {L::EFormat::CityGrid, "CityGrid", 48, 4, 3},
        {L::EFormat::CityRadial, "CityRadial", 48, 8, 3},
        {L::EFormat::CityConcentric, "CityConcentric", 48, 3, 3},
        {L::EFormat::CityCanal, "CityCanal", 48, 4, 3},
        {L::EFormat::CityIslands, "CityIslands", 48, 4, 3},
        {L::EFormat::CityTerraces, "CityTerraces", 48, 3, 3},
        {L::EFormat::CityTwoShores, "CityTwoShores", 48, 2, 3},
        {L::EFormat::CityGlacier, "CityGlacier", 48, 3, 3},
        {L::EFormat::CityCapital, "CityCapital", 72, 8, 3},
        {L::EFormat::CityHarbor, "CityHarbor", 48, 3, 3},
        {L::EFormat::CityShrineRing, "CityShrineRing", 32, 4, 3},
        {L::EFormat::TownDunes, "TownDunes", 20, 0, 2},
        {L::EFormat::TownMushroom, "TownMushroom", 20, 0, 2},
        {L::EFormat::TownKapishcheRing, "TownKapishcheRing", 24, 0, 2},
        {L::EFormat::TownKapishcheCamps, "TownKapishcheCamps", 24, 3, 2},
        {L::EFormat::TownDunesCaravan, "TownDunesCaravan", 16, 0, 2},
        {L::EFormat::TownLowlandsBoiling, "TownLowlandsBoiling", 24, 0, 2},
        {L::EFormat::TownBaronyCastle, "TownBaronyCastle", 24, 2, 2},
        {L::EFormat::TownBaronyCove, "TownBaronyCove", 24, 0, 2},
        {L::EFormat::TownSteppeRing, "TownSteppeRing", 48, 8, 2},
        {L::EFormat::VillageSteppeFort, "VillageSteppeFort", 12, 0, 1},
        {L::EFormat::VillageMarshPump, "VillageMarshPump", 12, 0, 1},
        {L::EFormat::CityOkoCathedral, "CityOkoCathedral", 48, 4, 3},
        {L::EFormat::CityCrossingDyuker, "CityCrossingDyuker", 48, 2, 3},
        {L::EFormat::TownCrossingFerry, "TownCrossingFerry", 16, 5, 2},
        {L::EFormat::CityCapitalVertical, "CityCapitalVertical", 72, 4, 3},
        {L::EFormat::TownGovernorate, "TownGovernorate", 24, 2, 2},
        {L::EFormat::CityGovernorateFactory, "CityGovernorateFactory", 48, 4, 3},
        {L::EFormat::VillageSteppeMill, "VillageSteppeMill", 6, 0, 1}
    };

    void TestFormats()
    {
        Expect(sizeof(Formats) / sizeof(Formats[0]) == static_cast<std::size_t>(L::EFormat::Count), "39 formats");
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
            Expect(Close(Safe.Radius, L::IsVillage(Test.Format) ? 1800.0f : (L::IsTown(Test.Format) ? 3200.0f : (L::IsCapital(Test.Format) ? 6500.0f : 5000.0f))), (Label + ": radius").c_str());
            const std::vector<L::FItem> Items = Build(S);
            Expect(!Items.empty(), (Label + ": non-empty").c_str());
            Expect(Houses(Items) == Test.Houses, (Label + ": emitted house count").c_str());
            Expect(AllFinite(Items), (Label + ": finite output and positive scale").c_str());
            Expect(Same(Items, Build(S)), (Label + ": deterministic").c_str());
        }
    }

    void TestDefaultRing()
    {
        const L::FSettings S;
        const std::vector<L::FItem> Items = Build(S);
        Expect(Houses(Items) == 8, "default ring has eight houses");
        Expect(Count(Items, L::ERole::Ground) == 1, "default ground");
        Expect(Count(Items, L::ERole::Road) == 2, "default cross roads");
        Expect(Count(Items, L::ERole::Plaza) == 1, "default plaza");
        Expect(Count(Items, L::ERole::Roof) == 16, "default two roof parts per house");
        Expect(Count(Items, L::ERole::Door) == 9, "default house and tower doors");
        Expect(Count(Items, L::ERole::Window) == 17, "default house and tower windows");
        Expect(Count(Items, L::ERole::WellBase) == 1, "default well base");
        Expect(Count(Items, L::ERole::TowerWall) == 1, "default tower wall");
        Expect(Count(Items, L::ERole::Trunk) == 12, "default twelve trees");
        Expect(Count(Items, L::ERole::Canopy) == 24, "default two canopy instances per tree");
        Expect(Count(Items, L::ERole::Crate) == 8 && Count(Items, L::ERole::Barrel) == 8, "default props");
        Expect(Count(Items, L::ERole::Vein) == 1, "default vein marker");
        for (const L::FItem& Item : Items)
        {
            if (Item.Role == L::ERole::Wall)
            {
                const float Radius = std::sqrt(Item.Location.X * Item.Location.X + Item.Location.Y * Item.Location.Y);
                Expect(Radius > 1100.0f && Radius < 1350.0f, "houses are on the ring");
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
        Expect(Houses(Minimal) == 8, "features off retain houses");
        Expect(Count(Minimal, L::ERole::Roof) == 16, "features off retain house roofs");
        Expect(Count(Minimal, L::ERole::Ground) == 0 && Count(Minimal, L::ERole::Road) == 0 && Count(Minimal, L::ERole::TowerWall) == 0 && Count(Minimal, L::ERole::WellBase) == 0 && Count(Minimal, L::ERole::Trunk) == 0 && Count(Minimal, L::ERole::Fence) == 0 && Count(Minimal, L::ERole::FenceRail) == 0 && Count(Minimal, L::ERole::Crate) == 0 && Count(Minimal, L::ERole::Vein) == 0, "feature switches suppress respective roles");
        Expect(Count(Minimal, L::ERole::Door) == 0 && Count(Minimal, L::ERole::Window) == 0, "details suppress door and windows");

        S = {};
        S.bHouseWhole = S.bTowerWhole = S.bWellWhole = S.bTreeWhole = S.bFenceWhole = true;
        const std::vector<L::FItem> Whole = Build(S);
        Expect(Count(Whole, L::ERole::House) == 8 && Count(Whole, L::ERole::Wall) == 0 && Count(Whole, L::ERole::Roof) == 0, "whole house replaces component parts");
        Expect(Count(Whole, L::ERole::Tower) == 1 && Count(Whole, L::ERole::TowerWall) == 0 && Count(Whole, L::ERole::TowerRoof) == 0, "whole tower replaces component parts");
        Expect(Count(Whole, L::ERole::Well) == 1 && Count(Whole, L::ERole::WellBase) == 0, "whole well replaces component parts");
        Expect(Count(Whole, L::ERole::Tree) == 12 && Count(Whole, L::ERole::Trunk) == 0 && Count(Whole, L::ERole::Canopy) == 0, "whole tree replaces component parts");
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
        Expect(L::SteppeRings(48) == 6 && L::SteppeRings(72) == 7 && L::SteppeRings(1) == 1, "steppe rings are six or seven and clamp for small counts");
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
        for (const L::FItem& Item : Items) if (Item.Role == L::ERole::Wall) Expect(Item.District == 2 && std::abs(Item.Location.X) < 0.40f * L::Sanitize(S).Radius, "ferry housing is on the central island");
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
        const L::FSettings Safe = L::Sanitize(S);
        Expect(Safe.Format == L::EFormat::VillageRing, "invalid format falls back");
        Expect(Safe.HouseCount == 160 && Safe.TreeCount == 0, "count clamps");
        Expect(Close(Safe.Radius, 1800.0f) && Close(Safe.HouseScale, 1.0f), "non-finite input fallback");
        Expect(Safe.DistrictCount == 8 && Safe.CityFloors == 8 && Close(Safe.StreetWidth, 80.0f), "district floor and street clamps");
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
    TestSanitizeAndExtremeValues();
    std::cout << Assertions << " assertions, " << Failures << " failures\n";
    return Failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
