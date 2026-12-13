#pragma once

#include <cmath>
#include <cstdint>

// This header deliberately depends only on the C++ standard library. It is the
// same layout kernel used by the Unreal PCG element and the standalone tests.
namespace MedievalVillage::Layout
{
    struct FVector3
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    enum class ERole : std::uint8_t
    {
        Ground, Road, Plaza, House, Wall, Roof, Timber, Door, Window,
        Tower, TowerWall, TowerRoof, Well, WellBase, WellPost, WellRoof, WellWater,
        Tree, Trunk, Canopy, Fence, FencePost, Prop, Crate, Barrel,
        CityWall, CityGate, CityTower, DistrictPlaza, Landmark, Rail, RailSleeper,
        Water, Bridge, Dock, MarketStall, Chapel, Industrial, Civic, Vein, CanalBank, Terrace, FenceRail, Count
    };

    // Keep these numeric values synchronized with EVillageSettlementFormat (the reflected Unreal enum).
    enum class EFormat : std::uint8_t
    {
        VillageRing = 0, VillageStation = 1, VillageClearing = 2, VillageRiver = 3,
        VillageMarsh = 4, VillageHill = 5, TownGrid = 6, TownFort = 7, TownMarket = 8,
        TownIndustrial = 9, CityGrid = 10, CityRadial = 11, CityConcentric = 12,
        CityCanal = 13, CityIslands = 14, CityTerraces = 15, CityTwoShores = 16,
        CityGlacier = 17, CityCapital = 18, CityHarbor = 19, CityShrineRing = 20,
        TownDunes = 21, TownMushroom = 22, Count
    };

    struct FSettings
    {
        int HouseCount = -1;
        int TreeCount = 12;
        float Radius = -1.0f;
        float HouseScale = 1.0f;
        float TreeScale = 1.0f;
        float TowerScale = 1.0f;
        float WellScale = 1.0f;
        float FenceScale = 1.0f;
        int Seed = 1337;
        bool bGround = true;
        bool bRoads = true;
        bool bTower = true;
        bool bWell = true;
        bool bTrees = true;
        bool bFences = true;
        bool bProps = true;
        bool bDetails = true;
        bool bHouseWhole = false;
        bool bTowerWhole = false;
        bool bWellWhole = false;
        bool bTreeWhole = false;
        bool bFenceWhole = false;
        EFormat Format = EFormat::VillageRing;
        int DistrictCount = 0;
        int CityFloors = 3;
        float StreetWidth = 180.0f;
        bool bCityWalls = true;
        bool bCityLandmarks = true;
        bool bWater = true;
        bool bRail = true;
        bool bVeins = true;
        bool bLandmarkWhole = false;
    };

    struct FItem
    {
        ERole Role = ERole::Count;
        FVector3 Location;
        FVector3 Scale{1.0f, 1.0f, 1.0f};
        float Pitch = 0.0f;
        float Yaw = 0.0f;
        float Roll = 0.0f;
        int Seed = 0;
        int District = 0;
    };

    inline constexpr float Pi = 3.14159265358979323846f;

    inline int ClampInt(int Value, int Min, int Max)
    {
        return Value < Min ? Min : (Value > Max ? Max : Value);
    }

    inline float ClampFloat(float Value, float Min, float Max)
    {
        return Value < Min ? Min : (Value > Max ? Max : Value);
    }

    inline float Finite(float Value, float Default)
    {
        return std::isfinite(Value) ? Value : Default;
    }

    inline bool IsVillage(EFormat Format)
    {
        return Format <= EFormat::VillageHill;
    }

    inline bool IsTown(EFormat Format)
    {
        return Format == EFormat::TownGrid || Format == EFormat::TownFort || Format == EFormat::TownMarket ||
            Format == EFormat::TownIndustrial || Format == EFormat::TownDunes || Format == EFormat::TownMushroom;
    }

    inline bool IsCity(EFormat Format)
    {
        return !IsVillage(Format) && !IsTown(Format) && Format < EFormat::Count;
    }

    inline int DefaultHouses(EFormat Format)
    {
        switch (Format)
        {
            case EFormat::VillageRing: case EFormat::VillageStation: return 8;
            case EFormat::VillageHill: return 6;
            case EFormat::VillageClearing: case EFormat::VillageRiver: return 10;
            case EFormat::VillageMarsh: return 12;
            case EFormat::TownGrid: case EFormat::TownFort: case EFormat::TownMarket: return 24;
            case EFormat::TownIndustrial: return 28;
            case EFormat::TownDunes: case EFormat::TownMushroom: return 20;
            case EFormat::CityCapital: return 72;
            case EFormat::CityShrineRing: return 32;
            default: return 48;
        }
    }

    inline float DefaultRadius(EFormat Format)
    {
        if (IsVillage(Format)) return 1800.0f;
        if (IsTown(Format)) return 3200.0f;
        if (Format == EFormat::CityCapital) return 6500.0f;
        return 5000.0f;
    }

    inline int DefaultDistricts(EFormat Format)
    {
        switch (Format)
        {
            case EFormat::CityGrid: case EFormat::CityCanal: case EFormat::CityIslands: case EFormat::CityShrineRing: return 4;
            case EFormat::CityRadial: case EFormat::CityCapital: return 8;
            case EFormat::CityConcentric: case EFormat::CityTerraces: case EFormat::CityGlacier: case EFormat::CityHarbor: return 3;
            case EFormat::CityTwoShores: return 2;
            case EFormat::TownGrid: case EFormat::TownFort: case EFormat::TownMarket: case EFormat::TownIndustrial: return 2;
            default: return 0;
        }
    }

    inline int FloorsFor(const FSettings& S)
    {
        return IsVillage(S.Format) ? 1 : (IsTown(S.Format) ? 2 : S.CityFloors);
    }

    inline bool UsesWater(EFormat Format)
    {
        return Format == EFormat::VillageRiver || Format == EFormat::VillageMarsh || Format == EFormat::CityCanal ||
            Format == EFormat::CityIslands || Format == EFormat::CityTwoShores || Format == EFormat::CityGlacier || Format == EFormat::CityHarbor;
    }

    inline bool UsesRail(EFormat Format)
    {
        return Format == EFormat::VillageStation || Format == EFormat::TownFort || Format == EFormat::TownIndustrial ||
            Format == EFormat::CityGrid || Format == EFormat::CityCapital || Format == EFormat::CityHarbor;
    }

    inline bool UsesMarket(EFormat Format)
    {
        return Format == EFormat::TownMarket || Format == EFormat::TownGrid || Format == EFormat::CityGrid ||
            Format == EFormat::CityRadial || Format == EFormat::CityCanal || Format == EFormat::CityHarbor || Format == EFormat::CityCapital;
    }

    inline FSettings Sanitize(FSettings Settings)
    {
        if (Settings.Format >= EFormat::Count) Settings.Format = EFormat::VillageRing;
        Settings.HouseCount = Settings.HouseCount < 0 ? DefaultHouses(Settings.Format) : ClampInt(Settings.HouseCount, 0, 160);
        Settings.TreeCount = ClampInt(Settings.TreeCount, 0, 100);
        Settings.Radius = !std::isfinite(Settings.Radius) || Settings.Radius < 0.0f ? DefaultRadius(Settings.Format) : ClampFloat(Settings.Radius, 1000.0f, 100000.0f);
        Settings.HouseScale = ClampFloat(Finite(Settings.HouseScale, 1.0f), 0.5f, 2.0f);
        Settings.TreeScale = ClampFloat(Finite(Settings.TreeScale, 1.0f), 0.5f, 2.0f);
        Settings.TowerScale = ClampFloat(Finite(Settings.TowerScale, 1.0f), 0.5f, 2.0f);
        Settings.WellScale = ClampFloat(Finite(Settings.WellScale, 1.0f), 0.5f, 2.0f);
        Settings.FenceScale = ClampFloat(Finite(Settings.FenceScale, 1.0f), 0.5f, 2.0f);
        Settings.DistrictCount = Settings.DistrictCount <= 0 ? DefaultDistricts(Settings.Format) : ClampInt(Settings.DistrictCount, 0, 8);
        Settings.CityFloors = ClampInt(Settings.CityFloors, 1, 8);
        Settings.StreetWidth = ClampFloat(Finite(Settings.StreetWidth, 180.0f), 80.0f, 600.0f);
        return Settings;
    }

    inline std::uint32_t Mix(std::uint32_t Value)
    {
        Value ^= Value >> 16;
        Value *= 0x7feb352du;
        Value ^= Value >> 15;
        Value *= 0x846ca68bu;
        return Value ^ (Value >> 16);
    }

    inline std::uint32_t Hash(int Seed, int Index)
    {
        return Mix(static_cast<std::uint32_t>(Seed) ^ (static_cast<std::uint32_t>(Index) + 0x9e3779b9u + (static_cast<std::uint32_t>(Seed) << 6) + (static_cast<std::uint32_t>(Seed) >> 2)));
    }

    inline int PointSeed(int Seed, int Index)
    {
        const std::uint32_t Value = Hash(Seed, Index);
        return static_cast<int>(Value & 0x7fffffffu);
    }

    inline float Unit(int Seed, int Index)
    {
        return static_cast<float>(Hash(Seed, Index) & 0x00ffffffu) / 16777215.0f;
    }

    inline FVector3 RotateLocal(const FVector3& Position, float Yaw)
    {
        const float Radians = Yaw * Pi / 180.0f;
        const float C = std::cos(Radians);
        const float S = std::sin(Radians);
        return {Position.X * C - Position.Y * S, Position.X * S + Position.Y * C, Position.Z};
    }

    inline FVector3 Add(const FVector3& A, const FVector3& B)
    {
        return {A.X + B.X, A.Y + B.Y, A.Z + B.Z};
    }

    inline float EffectiveHouseScale(const FSettings& Settings, int RingCount, float RingRadius)
    {
        if (RingCount <= 1)
        {
            return Settings.HouseScale;
        }
        const float Available = (2.0f * Pi * RingRadius / static_cast<float>(RingCount)) / 420.0f;
        return ClampFloat(Settings.HouseScale, 0.5f, Available < 0.5f ? 0.5f : Available);
    }

    template <typename TEmit>
    inline void BuildVillageRing(const FSettings& InSettings, TEmit&& Emit)
    {
        const FSettings S = Sanitize(InSettings);
        int Serial = 0;
        const auto EmitItem = [&](ERole Role, const FVector3& Location, const FVector3& Scale, float Pitch = 0.0f, float Yaw = 0.0f, float Roll = 0.0f)
        {
            Emit(FItem{Role, Location, Scale, Pitch, Yaw, Roll, PointSeed(S.Seed, Serial)});
            ++Serial;
        };

        const auto EmitLocal = [&](ERole Role, const FVector3& Center, float Yaw, const FVector3& Local, const FVector3& Scale, float Pitch = 0.0f, float LocalYaw = 0.0f, float Roll = 0.0f)
        {
            EmitItem(Role, Add(Center, RotateLocal(Local, Yaw)), Scale, Pitch, Yaw + LocalYaw, Roll);
        };

        if (S.bGround)
        {
            EmitItem(ERole::Ground, {0.0f, 0.0f, -10.0f}, {S.Radius * 2.6f / 100.0f, S.Radius * 2.6f / 100.0f, 0.20f});
        }

        if (S.bRoads)
        {
            EmitItem(ERole::Road, {0.0f, 0.0f, 2.0f}, {S.Radius * 1.78f / 100.0f, S.StreetWidth / 100.0f, 0.10f});
            EmitItem(ERole::Road, {0.0f, 0.0f, 2.0f}, {S.StreetWidth / 100.0f, S.Radius * 1.78f / 100.0f, 0.10f});
            EmitItem(ERole::Plaza, {0.0f, 0.0f, 4.0f}, {7.2f, 7.2f, 0.12f});
        }

        const int RingCountTotal = S.HouseCount <= 12 ? 1 : ((S.HouseCount + 11) / 12);
        for (int Index = 0; Index < S.HouseCount; ++Index)
        {
            const int Ring = Index / 12;
            const int RingIndex = Index % 12;
            const int RingCount = S.HouseCount - Ring * 12 < 12 ? S.HouseCount - Ring * 12 : 12;
            const float RingRadius = S.Radius * (RingCountTotal == 1 ? 0.68f : (RingCountTotal == 2 ? 0.68f + 0.28f * static_cast<float>(Ring) : 0.42f + 0.54f * static_cast<float>(Ring) / static_cast<float>(RingCountTotal - 1)));
            const float Angle = (Ring % 2 ? 15.0f : 25.0f) + 360.0f * static_cast<float>(RingIndex) / static_cast<float>(RingCount);
            const float Radians = Angle * Pi / 180.0f;
            const float Jitter = (Unit(S.Seed, 1000 + Index) - 0.5f) * S.Radius * 0.025f;
            const FVector3 Center{std::cos(Radians) * (RingRadius + Jitter), std::sin(Radians) * (RingRadius + Jitter), 0.0f};
            const float Facing = Angle + 180.0f;
            const float Scale = EffectiveHouseScale(S, RingCount, RingRadius);
            const float Height = (250.0f + Unit(S.Seed, 2000 + Index) * 55.0f) * Scale;
            const float Width = 320.0f * Scale;
            const float Depth = 260.0f * Scale;

            if (S.bHouseWhole)
            {
                EmitItem(ERole::House, Center, {Scale, Scale, Scale}, 0.0f, Facing);
            }
            else
            {
                EmitLocal(ERole::Wall, Center, Facing, {0.0f, 0.0f, Height * 0.5f}, {Width / 100.0f, Depth / 100.0f, Height / 100.0f});
                const float RoofZ = Height + 42.0f * Scale;
                const float RoofWidth = 180.0f * Scale;
                EmitLocal(ERole::Roof, Center, Facing, {0.0f, -72.0f * Scale, RoofZ}, {(Width + 35.0f * Scale) / 100.0f, RoofWidth / 100.0f, 0.16f * Scale}, 0.0f, 0.0f, 35.0f);
                EmitLocal(ERole::Roof, Center, Facing, {0.0f, 72.0f * Scale, RoofZ}, {(Width + 35.0f * Scale) / 100.0f, RoofWidth / 100.0f, 0.16f * Scale}, 0.0f, 0.0f, -35.0f);
                EmitLocal(ERole::Timber, Center, Facing, {0.0f, 0.0f, Height + 95.0f * Scale}, {(Width + 45.0f * Scale) / 100.0f, 0.17f * Scale, 0.17f * Scale});

                if (S.bDetails)
                {
                    EmitLocal(ERole::Door, Center, Facing, {Width * 0.5f + 2.0f, 0.0f, 75.0f * Scale}, {0.12f * Scale, 0.72f * Scale, 1.5f * Scale});
                    EmitLocal(ERole::Window, Center, Facing, {Width * 0.5f + 3.0f, -75.0f * Scale, 140.0f * Scale}, {0.10f * Scale, 0.52f * Scale, 0.65f * Scale});
                    EmitLocal(ERole::Window, Center, Facing, {Width * 0.5f + 3.0f, 75.0f * Scale, 140.0f * Scale}, {0.10f * Scale, 0.52f * Scale, 0.65f * Scale});
                    for (int Corner = 0; Corner < 4; ++Corner)
                    {
                        const float X = (Corner & 1) ? Width * 0.5f : -Width * 0.5f;
                        const float Y = (Corner & 2) ? Depth * 0.5f : -Depth * 0.5f;
                        EmitLocal(ERole::Timber, Center, Facing, {X, Y, Height * 0.5f}, {0.18f * Scale, 0.18f * Scale, Height / 100.0f});
                    }
                    EmitLocal(ERole::Timber, Center, Facing, {0.0f, 0.0f, Height - 12.0f * Scale}, {(Width + 8.0f * Scale) / 100.0f, (Depth + 8.0f * Scale) / 100.0f, 0.18f * Scale});
                    EmitLocal(ERole::Timber, Center, Facing, {-80.0f * Scale, 35.0f * Scale, Height + 80.0f * Scale}, {0.55f * Scale, 0.55f * Scale, 1.6f * Scale});
                }
            }

            if (S.bProps)
            {
                EmitLocal(ERole::Crate, Center, Facing, {Width * 0.5f + 70.0f * Scale, -100.0f * Scale, 35.0f * Scale}, {0.7f * Scale, 0.7f * Scale, 0.7f * Scale}, 0.0f, 12.0f);
                EmitLocal(ERole::Barrel, Center, Facing, {Width * 0.5f + 70.0f * Scale, 95.0f * Scale, 45.0f * Scale}, {0.65f * Scale, 0.65f * Scale, 0.9f * Scale});
            }
        }

        if (S.bWell)
        {
            const FVector3 Well{0.0f, 0.0f, 0.0f};
            if (S.bWellWhole)
            {
                EmitItem(ERole::Well, Well, {S.WellScale, S.WellScale, S.WellScale});
            }
            else
            {
                EmitItem(ERole::WellBase, {0.0f, 0.0f, 45.0f * S.WellScale}, {1.8f * S.WellScale, 1.8f * S.WellScale, 0.9f * S.WellScale});
                EmitItem(ERole::WellWater, {0.0f, 0.0f, 92.0f * S.WellScale}, {1.2f * S.WellScale, 1.2f * S.WellScale, 0.08f * S.WellScale});
                EmitItem(ERole::WellPost, {-60.0f * S.WellScale, 0.0f, 135.0f * S.WellScale}, {0.2f * S.WellScale, 0.2f * S.WellScale, 2.7f * S.WellScale});
                EmitItem(ERole::WellPost, {60.0f * S.WellScale, 0.0f, 135.0f * S.WellScale}, {0.2f * S.WellScale, 0.2f * S.WellScale, 2.7f * S.WellScale});
                EmitItem(ERole::WellRoof, {0.0f, 0.0f, 270.0f * S.WellScale}, {2.4f * S.WellScale, 2.4f * S.WellScale, 1.1f * S.WellScale});
            }
        }

        if (S.bTower)
        {
            const FVector3 Tower{S.Radius * 1.05f, 0.0f, 0.0f};
            if (S.bTowerWhole)
            {
                EmitItem(ERole::Tower, Tower, {S.TowerScale, S.TowerScale, S.TowerScale}, 0.0f, 180.0f);
            }
            else
            {
                EmitItem(ERole::TowerWall, {Tower.X, 0.0f, 300.0f * S.TowerScale}, {2.8f * S.TowerScale, 2.8f * S.TowerScale, 6.0f * S.TowerScale});
                EmitItem(ERole::TowerRoof, {Tower.X, 0.0f, 680.0f * S.TowerScale}, {4.0f * S.TowerScale, 4.0f * S.TowerScale, 2.8f * S.TowerScale});
                if (S.bDetails)
                {
                    EmitItem(ERole::Door, {Tower.X - 141.0f * S.TowerScale, 0.0f, 95.0f * S.TowerScale}, {0.15f * S.TowerScale, 0.8f * S.TowerScale, 1.9f * S.TowerScale});
                    EmitItem(ERole::Window, {Tower.X - 142.0f * S.TowerScale, 0.0f, 400.0f * S.TowerScale}, {0.10f * S.TowerScale, 0.5f * S.TowerScale, 0.8f * S.TowerScale});
                }
            }
        }

        if (S.bTrees)
        {
            for (int Index = 0; Index < S.TreeCount; ++Index)
            {
                const float Angle = 12.0f + 360.0f * static_cast<float>(Index) / static_cast<float>(S.TreeCount);
                const float Radians = Angle * Pi / 180.0f;
                const float Jitter = (Unit(S.Seed, 3000 + Index) - 0.5f) * S.Radius * 0.05f;
                const float Radius = S.Radius * 1.10f + Jitter;
                const FVector3 Tree{std::cos(Radians) * Radius, std::sin(Radians) * Radius, 0.0f};
                const float Variation = 0.85f + Unit(S.Seed, 4000 + Index) * 0.35f;
                const float Scale = S.TreeScale * Variation;
                if (S.bTreeWhole)
                {
                    EmitItem(ERole::Tree, Tree, {Scale, Scale, Scale}, 0.0f, Unit(S.Seed, 5000 + Index) * 360.0f);
                }
                else
                {
                    EmitItem(ERole::Trunk, {Tree.X, Tree.Y, 140.0f * Scale}, {0.55f * Scale, 0.55f * Scale, 2.8f * Scale});
                    EmitItem(ERole::Canopy, {Tree.X, Tree.Y, 350.0f * Scale}, {2.8f * Scale, 2.8f * Scale, 4.4f * Scale});
                    EmitItem(ERole::Canopy, {Tree.X, Tree.Y, 460.0f * Scale}, {2.15f * Scale, 2.15f * Scale, 3.3f * Scale});
                }
            }
        }

        if (S.bFences)
        {
            const int Segments = ClampInt(static_cast<int>(S.Radius / 95.0f), 16, 48);
            for (int Index = 0; Index < Segments; ++Index)
            {
                const float Angle = 360.0f * static_cast<float>(Index) / static_cast<float>(Segments);
                if (S.bTower && (Angle < 8.0f || Angle > 352.0f))
                {
                    continue;
                }
                const float Radians = Angle * Pi / 180.0f;
                const FVector3 Center{std::cos(Radians) * S.Radius * 1.20f, std::sin(Radians) * S.Radius * 1.20f, 0.0f};
                if (S.bFenceWhole)
                {
                    EmitItem(ERole::Fence, Center, {S.FenceScale, S.FenceScale, S.FenceScale}, 0.0f, Angle + 90.0f);
                }
                else
                {
                    EmitItem(ERole::FenceRail, {Center.X, Center.Y, 65.0f * S.FenceScale}, {1.8f * S.FenceScale, 0.18f * S.FenceScale, 0.16f * S.FenceScale}, 0.0f, Angle + 90.0f);
                    EmitItem(ERole::FenceRail, {Center.X, Center.Y, 105.0f * S.FenceScale}, {1.8f * S.FenceScale, 0.18f * S.FenceScale, 0.16f * S.FenceScale}, 0.0f, Angle + 90.0f);
                    EmitLocal(ERole::FencePost, Center, Angle + 90.0f, {-85.0f * S.FenceScale, 0.0f, 75.0f * S.FenceScale}, {0.22f * S.FenceScale, 0.22f * S.FenceScale, 1.5f * S.FenceScale});
                    EmitLocal(ERole::FencePost, Center, Angle + 90.0f, {85.0f * S.FenceScale, 0.0f, 75.0f * S.FenceScale}, {0.22f * S.FenceScale, 0.22f * S.FenceScale, 1.5f * S.FenceScale});
                }
            }
        }

        if (S.bVeins)
        {
            const FVector3 Vein{-S.Radius * 0.72f, -S.Radius * 0.72f, 0.0f};
            EmitItem(ERole::Vein, {Vein.X, Vein.Y, 100.0f}, {1.25f, 1.25f, 2.0f});
            if (S.bFences)
            {
                for (int Index = 0; Index < 4; ++Index)
                {
                    const float Angle = static_cast<float>(Index) * 90.0f;
                    const FVector3 Offset{std::cos(Angle * Pi / 180.0f) * 115.0f, std::sin(Angle * Pi / 180.0f) * 115.0f, 75.0f};
                    EmitItem(ERole::FenceRail, Add(Vein, Offset), {1.8f, 0.18f, 0.16f}, 0.0f, Angle + 90.0f);
                }
            }
        }
    }

    struct FPlot
    {
        FVector3 Center;
        float Yaw = 0.0f;
        float Scale = 1.0f;
        int District = 0;
    };

    inline float FitScale(float Scale, float Spacing)
    {
        return ClampFloat(Scale, 0.25f, Spacing / 420.0f < 0.25f ? 0.25f : Spacing / 420.0f);
    }

    inline float Degrees(float Radians)
    {
        return Radians * 180.0f / Pi;
    }

    inline FVector3 Polar(float Radius, float Angle, float Z = 0.0f)
    {
        const float Radians = Angle * Pi / 180.0f;
        return {std::cos(Radians) * Radius, std::sin(Radians) * Radius, Z};
    }

    inline int GridSide(int Count, bool bIndustrial = false)
    {
        int Side = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(Count) * (bIndustrial ? 1.65f : 1.35f))));
        if (Side < 3) Side = 3;
        if (Side % 2 == 0) ++Side;
        return Side;
    }

    inline FVector3 GridAt(int Index, int Count, float Radius, bool bIndustrial = false)
    {
        const int Side = GridSide(Count, bIndustrial);
        const int Mid = Side / 2;
        const float Step = Radius * 1.68f / static_cast<float>(Side - 1);
        int Current = 0;
        for (int Row = 0; Row < Side; ++Row)
        {
            for (int Column = 0; Column < Side; ++Column)
            {
                if (Row == Mid || Column == Mid || (bIndustrial && Row > Mid + 1 && Column > Mid + 1)) continue;
                if (Current++ == Index) return {static_cast<float>(Column - Mid) * Step, static_cast<float>(Row - Mid) * Step, 0.0f};
            }
        }
        return {};
    }

    inline FPlot RingPlot(const FSettings& S, int Index, int Count, int Rings, float Inner, float Outer, float Start = 25.0f)
    {
        if (Count <= 0) return {};
        Rings = ClampInt(Rings, 1, 8);
        const int PerRing = (Count + Rings - 1) / Rings;
        const int Ring = Index / PerRing;
        const int InRing = Index % PerRing;
        const int RingCount = Count - Ring * PerRing < PerRing ? Count - Ring * PerRing : PerRing;
        const float Radius = S.Radius * (Rings == 1 ? Outer : Inner + (Outer - Inner) * static_cast<float>(Ring) / static_cast<float>(Rings - 1));
        const float Angle = Start + (Ring % 2 ? 15.0f : 0.0f) + 360.0f * static_cast<float>(InRing) / static_cast<float>(RingCount);
        return {Polar(Radius, Angle), Angle + 180.0f, FitScale(S.HouseScale, 2.0f * Pi * Radius / static_cast<float>(RingCount)), Ring};
    }

    inline FPlot RadialPlot(const FSettings& S, int Index, int Count, int Spokes, float Inner = 0.30f, float Outer = 0.82f)
    {
        Spokes = ClampInt(Spokes, 4, 8);
        const int Spoke = Index % Spokes;
        const int Position = Index / Spokes;
        const int Slots = (Count + Spokes - 1) / Spokes;
        const float Angle = 360.0f * static_cast<float>(Spoke) / static_cast<float>(Spokes);
        const float Radius = S.Radius * (Inner + (Outer - Inner) * (static_cast<float>(Position) + 0.5f) / static_cast<float>(Slots));
        const float Side = Position % 2 ? 1.0f : -1.0f;
        const FVector3 Center = Add(Polar(Radius, Angle), Polar(S.Radius * 0.10f, Angle + 90.0f * Side));
        return {Center, Angle - 90.0f * Side, FitScale(S.HouseScale, S.Radius * (Outer - Inner) / static_cast<float>(Slots)), Spoke};
    }

    inline FPlot PlotFor(const FSettings& S, int Index)
    {
        const int Count = S.HouseCount;
        const float R = S.Radius;
        switch (S.Format)
        {
            case EFormat::VillageStation: case EFormat::VillageRiver:
            {
                const int Rows = Count > 24 ? 4 : 2;
                const int Row = Index % Rows;
                const int Slots = (Count + Rows - 1) / Rows;
                const float X = -0.78f * R + 1.56f * R * (static_cast<float>(Index / Rows) + 0.5f) / static_cast<float>(Slots);
                const float Y = (Rows == 2 ? (Row ? 0.27f : -0.27f) : (static_cast<float>(Row) - 1.5f) * 0.23f) * R;
                return {{X, Y, 0.0f}, Y > 0.0f ? -90.0f : 90.0f, FitScale(S.HouseScale, 1.56f * R / static_cast<float>(Slots)), Row};
            }
            case EFormat::VillageClearing:
                return RingPlot(S, Index, Count, Count > 12 ? 2 : 1, 0.49f, 0.72f);
            case EFormat::VillageHill:
                return RingPlot(S, Index, Count, Count > 16 ? 2 : 1, 0.38f, 0.62f);
            case EFormat::VillageMarsh:
            {
                FPlot Plot = RingPlot(S, Index, Count, Count > 16 ? 2 : 1, 0.53f, 0.78f, 22.5f);
                const float Angle = std::atan2(Plot.Center.Y, Plot.Center.X);
                const float Sector = 2.0f * Pi / 8.0f;
                const float Relative = std::fmod(Angle + Sector * 0.5f + 2.0f * Pi, Sector) - Sector * 0.5f;
                const float Polygon = std::cos(Sector * 0.5f) / std::cos(Relative);
                Plot.Center.X *= Polygon; Plot.Center.Y *= Polygon;
                return Plot;
            }
            case EFormat::TownDunes: case EFormat::TownMushroom:
                return RingPlot(S, Index, Count, S.Format == EFormat::TownDunes && Count > 16 ? 2 : 1, 0.52f, 0.78f);
            case EFormat::CityConcentric:
                return RingPlot(S, Index, Count, S.DistrictCount > 0 ? S.DistrictCount : 3, 0.42f, 0.88f);
            case EFormat::CityShrineRing:
                return RingPlot(S, Index, Count, Count > 40 ? 2 : 1, 0.76f, 0.92f);
            case EFormat::CityRadial:
                return RadialPlot(S, Index, Count, S.DistrictCount > 0 ? S.DistrictCount : 8);
            case EFormat::CityCapital:
            {
                if (Index % 4 == 0) return RingPlot(S, Index / 4, (Count + 3) / 4, 2, 0.74f, 0.92f, 22.5f);
                const int RadialIndex = Index - Index / 4 - 1;
                const int RadialCount = Count - (Count + 3) / 4;
                return RadialPlot(S, RadialIndex, RadialCount > 0 ? RadialCount : 1, S.DistrictCount > 0 ? S.DistrictCount : 8, 0.28f, 0.64f);
            }
            case EFormat::CityTerraces: case EFormat::CityGlacier:
            {
                const int Tiers = S.DistrictCount > 0 ? ClampInt(S.DistrictCount, 2, 5) : 3;
                const int Tier = Index % Tiers;
                const int Slots = (Count + Tiers - 1) / Tiers;
                const float X = -0.73f * R + 1.46f * R * (static_cast<float>(Index / Tiers) + 0.5f) / static_cast<float>(Slots);
                const float Y = (-0.62f + 1.24f * static_cast<float>(Tier) / static_cast<float>(Tiers - 1)) * R;
                const float Z = S.Format == EFormat::CityTerraces ? 180.0f * static_cast<float>(Tier) : 0.0f;
                return {{X, Y, Z}, Y >= 0.0f ? -90.0f : 90.0f, FitScale(S.HouseScale, 1.46f * R / static_cast<float>(Slots)), Tier};
            }
            case EFormat::CityTwoShores:
            {
                const int Side = Index % 2;
                const int Slots = (Count + 1) / 2;
                const float Y = -0.73f * R + 1.46f * R * (static_cast<float>(Index / 2) + 0.5f) / static_cast<float>(Slots);
                return {{(Side ? 0.55f : -0.55f) * R, Y, 0.0f}, Side ? 180.0f : 0.0f, FitScale(S.HouseScale, 1.46f * R / static_cast<float>(Slots)), Side};
            }
            case EFormat::CityIslands:
            {
                const int Island = Index % 4;
                const int PerIsland = (Count + 3) / 4;
                const int Side = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(PerIsland))));
                const int Slot = Index / 4;
                const float Step = R * 0.42f / static_cast<float>(Side > 1 ? Side - 1 : 1);
                const float X = (Island % 2 ? 0.45f : -0.45f) * R + (static_cast<float>(Slot % Side) - static_cast<float>(Side - 1) * 0.5f) * Step;
                const float Y = (Island / 2 ? 0.45f : -0.45f) * R + (static_cast<float>(Slot / Side) - static_cast<float>(Side - 1) * 0.5f) * Step;
                return {{X, Y, 0.0f}, Degrees(std::atan2(-Y, -X)), FitScale(S.HouseScale, Step), Island};
            }
            case EFormat::CityCanal:
            {
                FVector3 P = GridAt(Index, Count, R);
                P.X = 0.08f * R + (P.X + 0.84f * R) * (0.70f / 1.68f);
                P.Y *= 0.82f;
                const int Side = GridSide(Count);
                return {P, 180.0f, FitScale(S.HouseScale, R * 1.68f / static_cast<float>(Side - 1)), P.Y >= 0.0f ? 1 : 0};
            }
            case EFormat::CityHarbor:
            {
                const int Rows = Count > 36 ? 3 : 2;
                const int Row = Index % Rows;
                const int Slots = (Count + Rows - 1) / Rows;
                const float X = -0.75f * R + 1.50f * R * (static_cast<float>(Index / Rows) + 0.5f) / static_cast<float>(Slots);
                const float Y = (Rows == 2 ? 0.20f + 0.48f * static_cast<float>(Row) : 0.15f + 0.30f * static_cast<float>(Row)) * R;
                return {{X, Y, 0.0f}, -90.0f, FitScale(S.HouseScale, 1.50f * R / static_cast<float>(Slots)), Row};
            }
            default:
            {
                const bool bIndustrial = S.Format == EFormat::TownIndustrial;
                const FVector3 P = GridAt(Index, Count, R, bIndustrial);
                const int Side = GridSide(Count, bIndustrial);
                const int District = (P.X >= 0.0f ? 1 : 0) + (P.Y >= 0.0f ? 2 : 0);
                return {P, P.Y >= 0.0f ? -90.0f : 90.0f, FitScale(S.HouseScale, R * 1.68f / static_cast<float>(Side - 1)), District};
            }
        }
    }

    inline int DistrictFor(const FSettings& S, const FVector3& Position)
    {
        if (S.DistrictCount <= 0 || IsVillage(S.Format)) return 0;
        const int Count = ClampInt(S.DistrictCount, 1, 8);
        if (S.Format == EFormat::CityRadial || S.Format == EFormat::CityCapital)
        {
            const float Angle = std::fmod(Degrees(std::atan2(Position.Y, Position.X)) + 360.0f, 360.0f);
            return ClampInt(static_cast<int>(Angle / 360.0f * static_cast<float>(Count)), 0, Count - 1);
        }
        if (S.Format == EFormat::CityConcentric)
        {
            const float Radius = std::sqrt(Position.X * Position.X + Position.Y * Position.Y) / S.Radius;
            return ClampInt(static_cast<int>((Radius - 0.30f) / 0.70f * static_cast<float>(Count)), 0, Count - 1);
        }
        if (S.Format == EFormat::CityTerraces || S.Format == EFormat::CityGlacier)
        {
            return ClampInt(static_cast<int>((Position.Y / S.Radius + 0.75f) / 1.5f * static_cast<float>(Count)), 0, Count - 1);
        }
        if (S.Format == EFormat::CityTwoShores) return Position.X >= 0.0f ? 1 : 0;
        if (S.Format == EFormat::CityIslands) return (Position.X >= 0.0f ? 1 : 0) + (Position.Y >= 0.0f ? 2 : 0);
        return ((Position.X >= 0.0f ? 1 : 0) + (Position.Y >= 0.0f ? 2 : 0)) % Count;
    }

    template <typename TEmit>
    inline void BuildSettlement(const FSettings& S, TEmit&& Emit)
    {
        int Serial = 0;
        const auto EmitItem = [&](ERole Role, const FVector3& Location, const FVector3& Scale, float Pitch = 0.0f, float Yaw = 0.0f, float Roll = 0.0f)
        {
            Emit(FItem{Role, Location, Scale, Pitch, Yaw, Roll, PointSeed(S.Seed, Serial), DistrictFor(S, Location)});
            ++Serial;
        };
        const auto EmitLocal = [&](ERole Role, const FVector3& Center, float Yaw, const FVector3& Local, const FVector3& Scale, float Pitch = 0.0f, float LocalYaw = 0.0f, float Roll = 0.0f)
        {
            EmitItem(Role, Add(Center, RotateLocal(Local, Yaw)), Scale, Pitch, Yaw + LocalYaw, Roll);
        };
        const auto Segment = [&](ERole Role, const FVector3& A, const FVector3& B, float Width, float Height, float ZOffset = 0.0f)
        {
            const float DX = B.X - A.X;
            const float DY = B.Y - A.Y;
            const float Length = std::sqrt(DX * DX + DY * DY);
            if (Length < 1.0f) return;
            EmitItem(Role, {(A.X + B.X) * 0.5f, (A.Y + B.Y) * 0.5f, (A.Z + B.Z) * 0.5f + ZOffset}, {Length / 100.0f, Width / 100.0f, Height / 100.0f}, 0.0f, Degrees(std::atan2(DY, DX)));
        };
        const auto Ring = [&](ERole Role, float Radius, int Segments, float Width, float Height, float Z, bool bGates = false)
        {
            for (int Index = 0; Index < Segments; ++Index)
            {
                const float A = 360.0f * static_cast<float>(Index) / static_cast<float>(Segments);
                const float B = 360.0f * static_cast<float>(Index + 1) / static_cast<float>(Segments);
                if (bGates)
                {
                    const float Mid = (A + B) * 0.5f;
                    const float Cardinal = std::abs(std::fmod(Mid + 45.0f, 90.0f) - 45.0f);
                    if (Cardinal < 12.0f) continue;
                }
                Segment(Role, Polar(Radius, A, Z), Polar(Radius, B, Z), Width, Height);
            }
        };
        const auto Fence = [&](const FVector3& Center, float Yaw, float Scale)
        {
            EmitItem(ERole::FenceRail, Add(Center, {0.0f, 0.0f, 65.0f * Scale}), {1.8f * Scale, 0.18f * Scale, 0.16f * Scale}, 0.0f, Yaw);
            EmitItem(ERole::FenceRail, Add(Center, {0.0f, 0.0f, 105.0f * Scale}), {1.8f * Scale, 0.18f * Scale, 0.16f * Scale}, 0.0f, Yaw);
            EmitLocal(ERole::FencePost, Center, Yaw, {-85.0f * Scale, 0.0f, 75.0f * Scale}, {0.22f * Scale, 0.22f * Scale, 1.5f * Scale});
            EmitLocal(ERole::FencePost, Center, Yaw, {85.0f * Scale, 0.0f, 75.0f * Scale}, {0.22f * Scale, 0.22f * Scale, 1.5f * Scale});
        };

        const float R = S.Radius;
        const float W = S.StreetWidth;
        const EFormat Format = S.Format;
        const bool bGrid = Format == EFormat::TownGrid || Format == EFormat::TownFort || Format == EFormat::TownMarket || Format == EFormat::TownIndustrial || Format == EFormat::CityGrid;
        const bool bLinear = Format == EFormat::VillageStation || Format == EFormat::VillageRiver;
        const bool bRadial = Format == EFormat::CityRadial || Format == EFormat::CityCapital;
        const bool bRing = Format == EFormat::VillageClearing || Format == EFormat::VillageHill || Format == EFormat::VillageMarsh || Format == EFormat::TownDunes || Format == EFormat::TownMushroom || Format == EFormat::CityConcentric || Format == EFormat::CityShrineRing;

        if (S.bGround)
        {
            EmitItem(ERole::Ground, {0.0f, 0.0f, -10.0f}, {R * 2.6f / 100.0f, R * 2.6f / 100.0f, 0.20f});
        }

        if (S.bRoads)
        {
            if (bGrid)
            {
                const int Side = GridSide(S.HouseCount, Format == EFormat::TownIndustrial);
                const int Mid = Side / 2;
                const float Step = R * 1.68f / static_cast<float>(Side - 1);
                Segment(ERole::Road, {-0.96f * R, 0.0f, 3.0f}, {0.96f * R, 0.0f, 3.0f}, W, 10.0f);
                Segment(ERole::Road, {0.0f, -0.96f * R, 3.0f}, {0.0f, 0.96f * R, 3.0f}, W, 10.0f);
                for (int Index = 0; Index < Side - 1; ++Index)
                {
                    const float Position = (static_cast<float>(Index) + 0.5f - static_cast<float>(Mid)) * Step;
                    Segment(ERole::Road, {-0.92f * R, Position, 3.0f}, {0.92f * R, Position, 3.0f}, W * 0.78f, 10.0f);
                    Segment(ERole::Road, {Position, -0.92f * R, 3.0f}, {Position, 0.92f * R, 3.0f}, W * 0.78f, 10.0f);
                }
                EmitItem(ERole::Plaza, {0.0f, 0.0f, 6.0f}, {R * 0.16f / 100.0f, R * 0.16f / 100.0f, 0.12f});
            }
            else if (bLinear)
            {
                Segment(ERole::Road, {-0.94f * R, 0.0f, 3.0f}, {0.94f * R, 0.0f, 3.0f}, W, 10.0f);
                Segment(ERole::Road, {0.0f, -0.48f * R, 3.0f}, {0.0f, 0.48f * R, 3.0f}, W * 0.75f, 10.0f);
                EmitItem(ERole::Plaza, {0.0f, 0.0f, 6.0f}, {4.8f, 4.8f, 0.12f});
            }
            else if (bRadial)
            {
                const int Spokes = S.DistrictCount > 0 ? ClampInt(S.DistrictCount, 4, 8) : 8;
                for (int Index = 0; Index < Spokes; ++Index) Segment(ERole::Road, {0.0f, 0.0f, 3.0f}, Polar(R * 0.96f, 360.0f * static_cast<float>(Index) / static_cast<float>(Spokes), 3.0f), W, 10.0f);
                Ring(ERole::Road, R * 0.45f, 32, W * 0.80f, 10.0f, 3.0f);
                Ring(ERole::Road, R * 0.78f, 40, W * 0.80f, 10.0f, 3.0f);
                EmitItem(ERole::Plaza, {0.0f, 0.0f, 6.0f}, {R * 0.15f / 100.0f, R * 0.15f / 100.0f, 0.12f});
            }
            else if (bRing)
            {
                if (Format == EFormat::CityConcentric)
                {
                    Ring(ERole::Road, R * 0.53f, 24, W * 0.80f, 10.0f, 3.0f);
                    Ring(ERole::Road, R * 0.76f, 28, W * 0.80f, 10.0f, 3.0f);
                    Ring(ERole::Road, R * 0.96f, 32, W * 0.80f, 10.0f, 3.0f);
                }
                else if (Format == EFormat::TownDunes)
                {
                    Ring(ERole::Road, R * 0.64f, 28, W, 10.0f, 3.0f);
                    Ring(ERole::Road, R * 0.90f, 32, W * 0.80f, 10.0f, 3.0f);
                }
                else
                {
                    const float RoadRadius = Format == EFormat::VillageClearing ? 0.55f : (Format == EFormat::VillageMarsh ? 0.58f : (Format == EFormat::TownMushroom ? 0.60f : (Format == EFormat::CityShrineRing ? 0.78f : 0.78f)));
                    Ring(ERole::Road, R * RoadRadius, 32, W, 10.0f, 3.0f);
                }
                Segment(ERole::Road, {-0.88f * R, 0.0f, 3.0f}, {0.88f * R, 0.0f, 3.0f}, W * 0.75f, 10.0f);
                Segment(ERole::Road, {0.0f, -0.88f * R, 3.0f}, {0.0f, 0.88f * R, 3.0f}, W * 0.75f, 10.0f);
                EmitItem(ERole::Plaza, {0.0f, 0.0f, 6.0f}, {R * 0.15f / 100.0f, R * 0.15f / 100.0f, 0.12f});
            }
            else if (Format == EFormat::CityTerraces || Format == EFormat::CityGlacier)
            {
                const int Tiers = S.DistrictCount > 0 ? ClampInt(S.DistrictCount, 2, 5) : 3;
                for (int Tier = 0; Tier < Tiers; ++Tier)
                {
                    const float Y = (-0.62f + 1.24f * static_cast<float>(Tier) / static_cast<float>(Tiers - 1)) * R;
                    const float Z = Format == EFormat::CityTerraces ? 180.0f * static_cast<float>(Tier) : 0.0f;
                    const float Offset = Format == EFormat::CityTerraces ? R * 0.08f * 3.0f / static_cast<float>(Tiers) : R * 0.12f;
                    const float RoadY = Y + (Tier == Tiers - 1 ? -Offset : Offset);
                    Segment(ERole::Road, {-0.85f * R, RoadY, Z + 4.0f}, {0.85f * R, RoadY, Z + 4.0f}, W, 10.0f);
                }
                if (Format == EFormat::CityTerraces)
                {
                    for (int Tier = 0; Tier < Tiers - 1; ++Tier)
                    {
                        const float Y0 = (-0.62f + 1.24f * static_cast<float>(Tier) / static_cast<float>(Tiers - 1)) * R;
                        const float Y1 = (-0.62f + 1.24f * static_cast<float>(Tier + 1) / static_cast<float>(Tiers - 1)) * R;
                        for (int Step = 0; Step < 8; ++Step)
                        {
                            const float A = static_cast<float>(Step) / 8.0f;
                            const float B = static_cast<float>(Step + 1) / 8.0f;
                            Segment(ERole::Road, {0.86f * R, Y0 + (Y1 - Y0) * A, 180.0f * static_cast<float>(Tier) + 180.0f * A + 4.0f}, {0.86f * R, Y0 + (Y1 - Y0) * B, 180.0f * static_cast<float>(Tier) + 180.0f * B + 4.0f}, W, 10.0f);
                        }
                    }
                }
            }
            else if (Format == EFormat::CityCanal || Format == EFormat::CityHarbor)
            {
                Segment(ERole::Road, {-0.82f * R, 0.0f, 3.0f}, {0.88f * R, 0.0f, 3.0f}, W, 10.0f);
                if (Format == EFormat::CityCanal)
                {
                    Segment(ERole::Road, {0.0f, -0.78f * R, 3.0f}, {0.0f, 0.78f * R, 3.0f}, W, 10.0f);
                    Segment(ERole::Road, {0.43f * R, -0.78f * R, 3.0f}, {0.43f * R, 0.78f * R, 3.0f}, W, 10.0f);
                    Segment(ERole::Road, {0.85f * R, -0.78f * R, 3.0f}, {0.85f * R, 0.78f * R, 3.0f}, W, 10.0f);
                }
                else
                {
                    Segment(ERole::Road, {-0.88f * R, 0.45f * R, 3.0f}, {0.88f * R, 0.45f * R, 3.0f}, W, 10.0f);
                    Segment(ERole::Road, {-0.88f * R, 0.0f, 3.0f}, {-0.88f * R, 0.80f * R, 3.0f}, W, 10.0f);
                    Segment(ERole::Road, {0.88f * R, 0.0f, 3.0f}, {0.88f * R, 0.80f * R, 3.0f}, W, 10.0f);
                }
                EmitItem(ERole::Plaza, {0.28f * R, 0.0f, 6.0f}, {R * 0.13f / 100.0f, R * 0.13f / 100.0f, 0.12f});
            }
            else if (Format == EFormat::CityIslands)
            {
                Segment(ERole::Road, {-0.85f * R, 0.0f, 3.0f}, {0.85f * R, 0.0f, 3.0f}, W, 10.0f);
                Segment(ERole::Road, {0.0f, -0.85f * R, 3.0f}, {0.0f, 0.85f * R, 3.0f}, W, 10.0f);
                EmitItem(ERole::Plaza, {0.0f, 0.0f, 6.0f}, {R * 0.14f / 100.0f, R * 0.14f / 100.0f, 0.12f});
            }
            else if (Format == EFormat::CityTwoShores)
            {
                Segment(ERole::Road, {-0.72f * R, -0.85f * R, 3.0f}, {-0.72f * R, 0.85f * R, 3.0f}, W, 10.0f);
                Segment(ERole::Road, {0.72f * R, -0.85f * R, 3.0f}, {0.72f * R, 0.85f * R, 3.0f}, W, 10.0f);
                EmitItem(ERole::Plaza, {-0.55f * R, 0.0f, 6.0f}, {5.0f, 5.0f, 0.12f});
            }
        }

        if (S.bWater && UsesWater(Format))
        {
            if (Format == EFormat::CityCanal)
            {
                for (int Index = 0; Index < 5; ++Index)
                {
                    const float Y = (-0.62f + 0.31f * static_cast<float>(Index)) * R;
                    Segment(ERole::Water, {-0.88f * R, 0.0f, 2.0f}, {-0.04f * R, Y, 2.0f}, R * 0.13f, 8.0f);
                    Segment(ERole::CanalBank, {-0.88f * R, 0.0f, 4.0f}, {-0.04f * R, Y + R * 0.09f, 4.0f}, 45.0f, 15.0f);
                }
                Segment(ERole::Bridge, {-0.12f * R, 0.0f, 35.0f}, {0.18f * R, 0.0f, 35.0f}, W, 35.0f);
            }
            else if (Format == EFormat::CityIslands)
            {
                Segment(ERole::Water, {-0.95f * R, 0.0f, 2.0f}, {0.95f * R, 0.0f, 2.0f}, R * 0.22f, 8.0f);
                Segment(ERole::Water, {0.0f, -0.95f * R, 2.0f}, {0.0f, 0.95f * R, 2.0f}, R * 0.22f, 8.0f);
                Segment(ERole::Bridge, {-0.22f * R, 0.0f, 35.0f}, {0.22f * R, 0.0f, 35.0f}, W, 35.0f);
                Segment(ERole::Bridge, {0.0f, -0.22f * R, 35.0f}, {0.0f, 0.22f * R, 35.0f}, W, 35.0f);
            }
            else if (Format == EFormat::CityTwoShores)
            {
                Segment(ERole::Water, {0.0f, -0.95f * R, 2.0f}, {0.0f, 0.95f * R, 2.0f}, R * 0.28f, 8.0f);
                for (int Index = -1; Index <= 1; ++Index) Segment(ERole::Bridge, {-0.72f * R, static_cast<float>(Index) * R * 0.43f, 35.0f}, {0.72f * R, static_cast<float>(Index) * R * 0.43f, 35.0f}, W, 35.0f);
            }
            else if (Format == EFormat::CityGlacier)
            {
                for (int Index = -1; Index <= 1; Index += 2)
                {
                    Segment(ERole::Water, {-0.95f * R, static_cast<float>(Index) * R * 0.33f, 2.0f}, {0.95f * R, static_cast<float>(Index) * R * 0.33f, 2.0f}, R * 0.20f, 8.0f);
                    Segment(ERole::CanalBank, {-0.95f * R, static_cast<float>(Index) * R * 0.43f, 4.0f}, {0.95f * R, static_cast<float>(Index) * R * 0.43f, 4.0f}, 45.0f, 15.0f);
                }
                for (int Index = -1; Index <= 1; ++Index) Segment(ERole::Bridge, {static_cast<float>(Index) * R * 0.55f, -0.72f * R, 35.0f}, {static_cast<float>(Index) * R * 0.55f, 0.72f * R, 35.0f}, W, 35.0f);
            }
            else if (Format == EFormat::CityHarbor)
            {
                Segment(ERole::Water, {-0.95f * R, -0.50f * R, 2.0f}, {0.95f * R, -0.50f * R, 2.0f}, R * 0.75f, 8.0f);
                Segment(ERole::CanalBank, {-0.95f * R, -0.08f * R, 4.0f}, {0.95f * R, -0.08f * R, 4.0f}, 70.0f, 18.0f);
                for (int Index = -1; Index <= 1; ++Index) Segment(ERole::Dock, {static_cast<float>(Index) * R * 0.55f, -0.10f * R, 25.0f}, {static_cast<float>(Index) * R * 0.55f, -0.75f * R, 25.0f}, W * 0.85f, 30.0f);
            }
            else if (Format == EFormat::VillageRiver)
            {
                Segment(ERole::Water, {-0.95f * R, -0.60f * R, 2.0f}, {0.95f * R, -0.60f * R, 2.0f}, R * 0.32f, 8.0f);
                Segment(ERole::CanalBank, {-0.95f * R, -0.42f * R, 4.0f}, {0.95f * R, -0.42f * R, 4.0f}, 35.0f, 15.0f);
                for (int Index = -1; Index <= 1; Index += 2) Segment(ERole::Dock, {static_cast<float>(Index) * R * 0.45f, -0.40f * R, 25.0f}, {static_cast<float>(Index) * R * 0.45f, -0.75f * R, 25.0f}, W * 0.75f, 25.0f);
                Segment(ERole::Bridge, {0.0f, -0.75f * R, 35.0f}, {0.0f, -0.25f * R, 35.0f}, W, 30.0f);
            }
            else if (Format == EFormat::VillageMarsh)
            {
                Ring(ERole::Water, R * 1.02f, 8, R * 0.22f, 8.0f, 2.0f);
                EmitItem(ERole::Water, {0.0f, 0.0f, 2.0f}, {R * 0.42f / 100.0f, R * 0.42f / 100.0f, 0.08f});
                for (int Index = 0; Index < 4; ++Index) Segment(ERole::Bridge, {0.0f, 0.0f, 25.0f}, Polar(R * 0.72f, static_cast<float>(Index) * 90.0f, 25.0f), W * 0.75f, 25.0f);
            }
        }

        if (Format == EFormat::CityTerraces)
        {
            const int Tiers = S.DistrictCount > 0 ? ClampInt(S.DistrictCount, 2, 5) : 3;
            for (int Tier = 0; Tier < Tiers; ++Tier)
            {
                const float Y = (-0.62f + 1.24f * static_cast<float>(Tier) / static_cast<float>(Tiers - 1)) * R;
                EmitItem(ERole::Terrace, {0.0f, Y, 180.0f * static_cast<float>(Tier) - 8.0f}, {R * 1.78f / 100.0f, R * 0.70f / static_cast<float>(Tiers) / 100.0f, 0.16f});
            }
        }

        if (S.bRail && UsesRail(Format))
        {
            const float Y = Format == EFormat::CityHarbor ? 0.03f * R : (Format == EFormat::VillageStation ? -0.10f * R : 0.92f * R);
            const float X0 = -0.95f * R;
            const float X1 = 0.95f * R;
            Segment(ERole::Rail, {X0, Y - 35.0f, 9.0f}, {X1, Y - 35.0f, 9.0f}, 12.0f, 14.0f);
            Segment(ERole::Rail, {X0, Y + 35.0f, 9.0f}, {X1, Y + 35.0f, 9.0f}, 12.0f, 14.0f);
            if (S.bDetails)
            {
                const int Sleepers = ClampInt(static_cast<int>(R / 160.0f), 8, 80);
                for (int Index = 0; Index < Sleepers; ++Index)
                {
                    const float X = X0 + (X1 - X0) * (static_cast<float>(Index) + 0.5f) / static_cast<float>(Sleepers);
                    EmitItem(ERole::RailSleeper, {X, Y, 6.0f}, {0.22f, 1.25f, 0.12f});
                }
            }
        }

        for (int Index = 0; Index < S.HouseCount; ++Index)
        {
            const FPlot Plot = PlotFor(S, Index);
            const FVector3& Center = Plot.Center;
            const float Scale = Plot.Scale;
            const int Floors = FloorsFor(S);
            const float Height = (250.0f + Unit(S.Seed, 2000 + Index) * 55.0f + static_cast<float>(Floors - 1) * 265.0f) * Scale;
            const float Width = 320.0f * Scale;
            const float Depth = 260.0f * Scale;
            const float Facing = Plot.Yaw;
            if (S.bHouseWhole)
            {
                EmitItem(ERole::House, Center, {Scale, Scale, Scale * (1.0f + static_cast<float>(Floors - 1) * 0.65f)}, 0.0f, Facing);
            }
            else
            {
                EmitLocal(ERole::Wall, Center, Facing, {0.0f, 0.0f, Height * 0.5f}, {Width / 100.0f, Depth / 100.0f, Height / 100.0f});
                const float RoofZ = Height + 42.0f * Scale;
                const float RoofWidth = 180.0f * Scale;
                EmitLocal(ERole::Roof, Center, Facing, {0.0f, -72.0f * Scale, RoofZ}, {(Width + 35.0f * Scale) / 100.0f, RoofWidth / 100.0f, 0.16f * Scale}, 0.0f, 0.0f, 35.0f);
                EmitLocal(ERole::Roof, Center, Facing, {0.0f, 72.0f * Scale, RoofZ}, {(Width + 35.0f * Scale) / 100.0f, RoofWidth / 100.0f, 0.16f * Scale}, 0.0f, 0.0f, -35.0f);
                EmitLocal(ERole::Timber, Center, Facing, {0.0f, 0.0f, Height + 95.0f * Scale}, {(Width + 45.0f * Scale) / 100.0f, 0.17f * Scale, 0.17f * Scale});
                if (S.bDetails)
                {
                    EmitLocal(ERole::Door, Center, Facing, {Width * 0.5f + 2.0f, 0.0f, 75.0f * Scale}, {0.12f * Scale, 0.72f * Scale, 1.5f * Scale});
                    for (int Floor = 0; Floor < Floors; ++Floor)
                    {
                        const float Z = (140.0f + static_cast<float>(Floor) * 265.0f) * Scale;
                        EmitLocal(ERole::Window, Center, Facing, {Width * 0.5f + 3.0f, -75.0f * Scale, Z}, {0.10f * Scale, 0.52f * Scale, 0.65f * Scale});
                        EmitLocal(ERole::Window, Center, Facing, {Width * 0.5f + 3.0f, 75.0f * Scale, Z}, {0.10f * Scale, 0.52f * Scale, 0.65f * Scale});
                        if (Floor > 0) EmitLocal(ERole::Timber, Center, Facing, {0.0f, 0.0f, static_cast<float>(Floor) * 265.0f * Scale}, {(Width + 8.0f * Scale) / 100.0f, (Depth + 8.0f * Scale) / 100.0f, 0.15f * Scale});
                    }
                    for (int Corner = 0; Corner < 4; ++Corner)
                    {
                        const float X = (Corner & 1) ? Width * 0.5f : -Width * 0.5f;
                        const float Y = (Corner & 2) ? Depth * 0.5f : -Depth * 0.5f;
                        EmitLocal(ERole::Timber, Center, Facing, {X, Y, Height * 0.5f}, {0.18f * Scale, 0.18f * Scale, Height / 100.0f});
                    }
                    EmitLocal(ERole::Timber, Center, Facing, {-80.0f * Scale, 35.0f * Scale, Height + 80.0f * Scale}, {0.55f * Scale, 0.55f * Scale, 1.6f * Scale});
                }
            }
            if (S.bProps)
            {
                EmitLocal(ERole::Crate, Center, Facing, {Width * 0.5f + 70.0f * Scale, -100.0f * Scale, 35.0f * Scale}, {0.7f * Scale, 0.7f * Scale, 0.7f * Scale}, 0.0f, 12.0f);
                EmitLocal(ERole::Barrel, Center, Facing, {Width * 0.5f + 70.0f * Scale, 95.0f * Scale, 45.0f * Scale}, {0.65f * Scale, 0.65f * Scale, 0.9f * Scale});
            }
        }

        if (S.bWell && IsVillage(Format))
        {
            const FVector3 Center = Format == EFormat::VillageHill ? FVector3{R * 0.20f, 0.0f, 0.0f} : FVector3{0.0f, 0.0f, 0.0f};
            if (S.bWellWhole) EmitItem(ERole::Well, Center, {S.WellScale, S.WellScale, S.WellScale});
            else
            {
                EmitItem(ERole::WellBase, Add(Center, {0.0f, 0.0f, 45.0f * S.WellScale}), {1.8f * S.WellScale, 1.8f * S.WellScale, 0.9f * S.WellScale});
                EmitItem(ERole::WellWater, Add(Center, {0.0f, 0.0f, 92.0f * S.WellScale}), {1.2f * S.WellScale, 1.2f * S.WellScale, 0.08f * S.WellScale});
                EmitItem(ERole::WellPost, Add(Center, {-60.0f * S.WellScale, 0.0f, 135.0f * S.WellScale}), {0.2f * S.WellScale, 0.2f * S.WellScale, 2.7f * S.WellScale});
                EmitItem(ERole::WellPost, Add(Center, {60.0f * S.WellScale, 0.0f, 135.0f * S.WellScale}), {0.2f * S.WellScale, 0.2f * S.WellScale, 2.7f * S.WellScale});
                EmitItem(ERole::WellRoof, Add(Center, {0.0f, 0.0f, 270.0f * S.WellScale}), {2.4f * S.WellScale, 2.4f * S.WellScale, 1.1f * S.WellScale});
            }
        }

        if (S.bTower && IsVillage(Format))
        {
            const FVector3 Tower{R * 1.05f, 0.0f, 0.0f};
            if (S.bTowerWhole) EmitItem(ERole::Tower, Tower, {S.TowerScale, S.TowerScale, S.TowerScale}, 0.0f, 180.0f);
            else
            {
                EmitItem(ERole::TowerWall, Add(Tower, {0.0f, 0.0f, 300.0f * S.TowerScale}), {2.8f * S.TowerScale, 2.8f * S.TowerScale, 6.0f * S.TowerScale});
                EmitItem(ERole::TowerRoof, Add(Tower, {0.0f, 0.0f, 680.0f * S.TowerScale}), {4.0f * S.TowerScale, 4.0f * S.TowerScale, 2.8f * S.TowerScale});
            }
        }

        if (S.bCityWalls && (IsCity(Format) || Format == EFormat::TownFort || Format == EFormat::TownDunes))
        {
            if (Format == EFormat::TownFort)
            {
                const float A = R * 0.95f;
                const FVector3 Corners[] = {{-A, -A, 0.0f}, {A, -A, 0.0f}, {A, A, 0.0f}, {-A, A, 0.0f}};
                for (int Index = 0; Index < 4; ++Index)
                {
                    const FVector3& P = Corners[Index]; const FVector3& Q = Corners[(Index + 1) % 4];
                    const FVector3 Mid{(P.X + Q.X) * 0.5f, (P.Y + Q.Y) * 0.5f, 0.0f};
                    const FVector3 D{(Q.X - P.X) * 0.05f, (Q.Y - P.Y) * 0.05f, 0.0f};
                    Segment(ERole::CityWall, P, Add(Mid, {-D.X, -D.Y, 0.0f}), 70.0f, 400.0f, 200.0f);
                    Segment(ERole::CityWall, Add(Mid, D), Q, 70.0f, 400.0f, 200.0f);
                    EmitItem(ERole::CityGate, Add(Mid, {0.0f, 0.0f, 225.0f}), {3.2f, 0.9f, 4.5f}, 0.0f, Index % 2 ? 90.0f : 0.0f);
                    if (S.bTower) EmitItem(ERole::CityTower, Add(P, {0.0f, 0.0f, 275.0f}), {3.5f, 3.5f, 5.5f});
                }
            }
            else
            {
                const int Walls = Format == EFormat::CityConcentric ? 3 : (Format == EFormat::CityCapital ? 2 : 1);
                for (int Wall = 0; Wall < Walls; ++Wall)
                {
                    const float Radius = R * (Walls == 1 ? 1.02f : (Format == EFormat::CityConcentric ? 0.58f + 0.44f * static_cast<float>(Wall) / static_cast<float>(Walls - 1) : 0.68f + 0.34f * static_cast<float>(Wall) / static_cast<float>(Walls - 1)));
                    Ring(ERole::CityWall, Radius, 32, 70.0f, 400.0f, 200.0f, true);
                }
                for (int Gate = 0; Gate < 4; ++Gate)
                {
                    const float Angle = static_cast<float>(Gate) * 90.0f;
                    const FVector3 P = Polar(R * 1.02f, Angle, 225.0f);
                    EmitItem(ERole::CityGate, P, {3.2f, 0.9f, 4.5f}, 0.0f, Angle + 90.0f);
                    if (S.bTower) EmitItem(ERole::CityTower, Add(Polar(R * 1.02f, Angle + 45.0f), {0.0f, 0.0f, 275.0f}), {3.5f, 3.5f, 5.5f});
                }
            }
        }

        if (S.bFences && (Format == EFormat::VillageClearing || Format == EFormat::VillageHill || Format == EFormat::VillageMarsh))
        {
            const int Segments = ClampInt(static_cast<int>(R / 95.0f), 16, 48);
            for (int Index = 0; Index < Segments; ++Index)
            {
                const float Angle = 360.0f * static_cast<float>(Index) / static_cast<float>(Segments);
                const FVector3 Center = Polar(R * (Format == EFormat::VillageMarsh ? 0.95f : 1.12f), Angle);
                if (S.bFenceWhole) EmitItem(ERole::Fence, Center, {S.FenceScale, S.FenceScale, S.FenceScale}, 0.0f, Angle + 90.0f);
                else Fence(Center, Angle + 90.0f, S.FenceScale);
            }
        }

        if (S.bTrees)
        {
            for (int Index = 0; Index < S.TreeCount; ++Index)
            {
                const float Angle = 12.0f + 360.0f * static_cast<float>(Index) / static_cast<float>(S.TreeCount);
                const float Jitter = (Unit(S.Seed, 3000 + Index) - 0.5f) * R * 0.05f;
                const FVector3 Tree = Polar(R * 1.12f + Jitter, Angle);
                const float Scale = S.TreeScale * (0.85f + Unit(S.Seed, 4000 + Index) * 0.35f);
                if (S.bTreeWhole) EmitItem(ERole::Tree, Tree, {Scale, Scale, Scale}, 0.0f, Unit(S.Seed, 5000 + Index) * 360.0f);
                else
                {
                    EmitItem(ERole::Trunk, Add(Tree, {0.0f, 0.0f, 140.0f * Scale}), {0.55f * Scale, 0.55f * Scale, 2.8f * Scale});
                    EmitItem(ERole::Canopy, Add(Tree, {0.0f, 0.0f, 350.0f * Scale}), {2.8f * Scale, 2.8f * Scale, 4.4f * Scale});
                    EmitItem(ERole::Canopy, Add(Tree, {0.0f, 0.0f, 460.0f * Scale}), {2.15f * Scale, 2.15f * Scale, 3.3f * Scale});
                }
            }
        }

        if (S.bCityLandmarks && (IsCity(Format) || IsTown(Format) || Format == EFormat::VillageHill))
        {
            const FVector3 Center = Format == EFormat::CityHarbor || Format == EFormat::CityCanal ? FVector3{0.38f * R, 0.0f, 0.0f} : FVector3{0.0f, 0.0f, 0.0f};
            if (S.bLandmarkWhole) EmitItem(ERole::Landmark, Center, {1.0f, 1.0f, 1.0f});
            else
            {
                EmitItem(ERole::Landmark, Add(Center, {0.0f, 0.0f, 250.0f}), {4.0f, 4.0f, 5.0f});
                if (S.bDetails)
                {
                    EmitItem(ERole::TowerRoof, Add(Center, {0.0f, 0.0f, 560.0f}), {5.0f, 5.0f, 2.0f});
                    EmitItem(ERole::Timber, Add(Center, {0.0f, 0.0f, 680.0f}), {0.3f, 0.3f, 1.6f});
                }
            }
            if (Format == EFormat::TownMushroom && S.bDetails && !S.bLandmarkWhole)
            {
                EmitItem(ERole::Canopy, Add(Center, {0.0f, 0.0f, 480.0f}), {8.0f, 8.0f, 2.8f});
            }
            if (Format == EFormat::CityShrineRing)
            {
                for (int Index = 0; Index < 16; ++Index)
                {
                    const float Angle = 360.0f * static_cast<float>(Index) / 16.0f;
                    const FVector3 Chapel = Polar(R * 0.62f, Angle);
                    EmitItem(ERole::Chapel, Add(Chapel, {0.0f, 0.0f, 140.0f}), {2.0f, 2.0f, 2.8f}, 0.0f, Angle + 180.0f);
                    if (S.bDetails) EmitItem(ERole::TowerRoof, Add(Chapel, {0.0f, 0.0f, 320.0f}), {2.8f, 2.8f, 1.3f});
                }
            }
            if (Format == EFormat::TownIndustrial)
            {
                for (int Index = 0; Index < 3; ++Index)
                {
                    const FVector3 Industrial{R * 1.02f, (-0.50f + 0.30f * static_cast<float>(Index)) * R, 0.0f};
                    EmitItem(ERole::Industrial, Add(Industrial, {0.0f, 0.0f, 180.0f}), {3.8f, 3.0f, 3.6f});
                    if (S.bDetails) EmitItem(ERole::Timber, Add(Industrial, {120.0f, 0.0f, 410.0f}), {0.65f, 0.65f, 4.0f});
                }
            }
            if (Format == EFormat::CityGrid || Format == EFormat::TownGrid || Format == EFormat::CityCapital)
            {
                EmitItem(ERole::Civic, {0.0f, R * 0.29f, 180.0f}, {4.0f, 3.0f, 3.6f});
            }
        }

        if (S.bRoads && S.DistrictCount > 0 && (IsCity(Format) || IsTown(Format)))
        {
            const int Count = ClampInt(S.DistrictCount, 1, 8);
            for (int Index = 0; Index < Count; ++Index)
            {
                FVector3 Plaza;
                if (bGrid)
                {
                    if (Index == 0) Plaza = {0.0f, R * 0.52f, 6.0f};
                    else if (Index == 1) Plaza = {0.0f, -R * 0.52f, 6.0f};
                    else if (Index == 2) Plaza = {R * 0.52f, 0.0f, 6.0f};
                    else Plaza = {-R * 0.52f, 0.0f, 6.0f};
                }
                else Plaza = Polar(R * 0.68f, 360.0f * static_cast<float>(Index) / static_cast<float>(Count), 6.0f);
                EmitItem(ERole::DistrictPlaza, Plaza, {R * 0.08f / 100.0f, R * 0.08f / 100.0f, 0.12f});
            }
        }

        if (S.bProps && UsesMarket(Format))
        {
            for (int Index = 0; Index < 8; ++Index)
            {
                const float Angle = 360.0f * static_cast<float>(Index) / 8.0f;
                const FVector3 MarketCenter = Format == EFormat::CityCanal || Format == EFormat::CityHarbor ? FVector3{0.28f * R, 0.0f, 0.0f} : FVector3{};
                const FVector3 Stall = Add(MarketCenter, Polar(R * 0.16f, Angle, 65.0f));
                EmitItem(ERole::MarketStall, Stall, {1.6f, 1.1f, 1.3f}, 0.0f, Angle + 90.0f);
            }
        }

        if (S.bVeins)
        {
            FVector3 Vein{-R * 0.72f, -R * 0.72f, 0.0f};
            if (Format == EFormat::CityHarbor) Vein = {0.90f * R, 0.86f * R, 0.0f};
            else if (Format == EFormat::VillageRiver) Vein = {-0.82f * R, 0.65f * R, 0.0f};
            else if (Format == EFormat::CityCanal) Vein = {0.90f * R, -0.82f * R, 0.0f};
            else if (Format == EFormat::VillageMarsh) Vein = {0.42f * R, 0.42f * R, 0.0f};
            else if (Format == EFormat::CityTwoShores) Vein = {-0.82f * R, -0.82f * R, 0.0f};
            EmitItem(ERole::Vein, Add(Vein, {0.0f, 0.0f, 100.0f}), {1.25f, 1.25f, 2.0f});
            if (S.bFences)
            {
                for (int Index = 0; Index < 4; ++Index)
                {
                    const float Angle = static_cast<float>(Index) * 90.0f;
                    const FVector3 Offset = Polar(115.0f, Angle);
                    Fence(Add(Vein, Offset), Angle + 90.0f, 1.0f);
                }
            }
        }
    }

    template <typename TEmit>
    inline void Build(const FSettings& InSettings, TEmit&& Emit)
    {
        const FSettings S = Sanitize(InSettings);
        if (S.Format == EFormat::VillageRing) BuildVillageRing(S, Emit);
        else BuildSettlement(S, Emit);
    }

    inline const char* RoleName(ERole Role)
    {
        switch (Role)
        {
            case ERole::Ground: return "Ground";
            case ERole::Road: return "Road";
            case ERole::Plaza: return "Plaza";
            case ERole::House: return "House";
            case ERole::Wall: return "Wall";
            case ERole::Roof: return "Roof";
            case ERole::Timber: return "Timber";
            case ERole::Door: return "Door";
            case ERole::Window: return "Window";
            case ERole::Tower: return "Tower";
            case ERole::TowerWall: return "TowerWall";
            case ERole::TowerRoof: return "TowerRoof";
            case ERole::Well: return "Well";
            case ERole::WellBase: return "WellBase";
            case ERole::WellPost: return "WellPost";
            case ERole::WellRoof: return "WellRoof";
            case ERole::WellWater: return "WellWater";
            case ERole::Tree: return "Tree";
            case ERole::Trunk: return "Trunk";
            case ERole::Canopy: return "Canopy";
            case ERole::Fence: return "Fence";
            case ERole::FenceRail: return "FenceRail";
            case ERole::FencePost: return "FencePost";
            case ERole::Prop: return "Prop";
            case ERole::Crate: return "Crate";
            case ERole::Barrel: return "Barrel";
            case ERole::CityWall: return "CityWall";
            case ERole::CityGate: return "CityGate";
            case ERole::CityTower: return "CityTower";
            case ERole::DistrictPlaza: return "DistrictPlaza";
            case ERole::Landmark: return "Landmark";
            case ERole::Rail: return "Rail";
            case ERole::RailSleeper: return "RailSleeper";
            case ERole::Water: return "Water";
            case ERole::Bridge: return "Bridge";
            case ERole::Dock: return "Dock";
            case ERole::MarketStall: return "MarketStall";
            case ERole::Chapel: return "Chapel";
            case ERole::Industrial: return "Industrial";
            case ERole::Civic: return "Civic";
            case ERole::Vein: return "Vein";
            case ERole::CanalBank: return "CanalBank";
            case ERole::Terrace: return "Terrace";
            default: return "Unknown";
        }
    }
}
