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
        {L::EFormat::TownMushroom, "TownMushroom", 20, 0, 2}
    };

    void TestFormats()
    {
        Expect(sizeof(Formats) / sizeof(Formats[0]) == static_cast<std::size_t>(L::EFormat::Count), "23 formats");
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
            Expect(Close(Safe.Radius, L::IsVillage(Test.Format) ? 1800.0f : (L::IsTown(Test.Format) ? 3200.0f : (Test.Format == L::EFormat::CityCapital ? 6500.0f : 5000.0f))), (Label + ": radius").c_str());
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
    TestSanitizeAndExtremeValues();
    std::cout << Assertions << " assertions, " << Failures << " failures\n";
    return Failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
