#pragma once

#include <utility>
// Included by MedievalVillageLayout.h after the format generators. Engine independent.
#include <algorithm>
#include <limits>
#include <map>

namespace MedievalVillage::Layout
{
    inline float Distance2D(const FVector3& A, const FVector3& B)
    {
        return std::sqrt((A.X - B.X) * (A.X - B.X) + (A.Y - B.Y) * (A.Y - B.Y));
    }

    inline FVector3 Subtract(const FVector3& A, const FVector3& B)
    {
        return {A.X - B.X, A.Y - B.Y, A.Z - B.Z};
    }

    inline FVector3 Lerp(const FVector3& A, const FVector3& B, float T)
    {
        return {A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T, A.Z + (B.Z - A.Z) * T};
    }

    inline float SmoothStep(float A, float B, float Value)
    {
        if (B <= A) return Value <= A ? 1.0f : 0.0f;
        const float T = ClampFloat((Value - A) / (B - A), 0.0f, 1.0f);
        return 1.0f - T * T * (3.0f - 2.0f * T);
    }

    struct FClosest
    {
        float Distance = std::numeric_limits<float>::max();
        FVector3 Point;
        FVector3 Direction{1.0f, 0.0f, 0.0f};
        float T = 0.0f;
        int Segment = -1;
    };

    inline FClosest ClosestSegment(const FVector3& P, const FVector3& A, const FVector3& B)
    {
        const float DX = B.X - A.X, DY = B.Y - A.Y;
        const float Length2 = DX * DX + DY * DY;
        const float T = Length2 > 0.0001f ? ClampFloat(((P.X - A.X) * DX + (P.Y - A.Y) * DY) / Length2, 0.0f, 1.0f) : 0.0f;
        const FVector3 Point = Lerp(A, B, T);
        const float Length = std::sqrt(Length2);
        return {Distance2D(P, Point), Point, Length > 0.001f ? FVector3{DX / Length, DY / Length, 0.0f} : FVector3{1.0f, 0.0f, 0.0f}, T, 0};
    }

    inline FClosest ClosestPath(const FVector3& P, const FPath& Path)
    {
        FClosest Result;
        if (Path.Points.size() < 2) return Result;
        const std::size_t Count = Path.bClosed ? Path.Points.size() : Path.Points.size() - 1;
        for (std::size_t Index = 0; Index < Count; ++Index)
        {
            FClosest Candidate = ClosestSegment(P, Path.Points[Index], Path.Points[(Index + 1) % Path.Points.size()]);
            if (Candidate.Distance < Result.Distance)
            {
                Candidate.Segment = static_cast<int>(Index);
                Result = Candidate;
            }
        }
        return Result;
    }

    inline bool ValidPath(const FPath& Path)
    {
        if (Path.Points.size() < 2) return false;
        for (const FVector3& P : Path.Points) if (!std::isfinite(P.X) || !std::isfinite(P.Y) || !std::isfinite(P.Z)) return false;
        return true;
    }

    inline bool HasStreets(const FSettings& S)
    {
        if ((!S.bUseStreetSplines && !S.bUseStreetSpline2 && !S.bUseStreetSpline3) || !S.bRoads) return false;
        for (const FPath& Path : S.Streets) if (ValidPath(Path)) return true;
        return false;
    }

    inline bool HasStream(const FSettings& S)
    {
        return S.bUseStreamSpline && S.bWater && ValidPath(S.Stream);
    }

    inline FClosest ClosestStreet(const FSettings& S, const FVector3& P)
    {
        FClosest Result;
        if (!HasStreets(S)) return Result;
        for (const FPath& Path : S.Streets)
        {
            const FClosest Candidate = ClosestPath(P, Path);
            if (Candidate.Distance < Result.Distance) Result = Candidate;
        }
        return Result;
    }

    inline bool IsPrimaryHouse(ERole Role)
    {
        return Role == ERole::House || Role == ERole::Wall;
    }

    inline bool IsTreeRoot(ERole Role)
    {
        return Role == ERole::Tree || Role == ERole::Trunk;
    }

    inline bool IsTreePart(ERole Role)
    {
        return Role == ERole::Tree || Role == ERole::Trunk || Role == ERole::Canopy || Role == ERole::Mushroom;
    }

    inline bool ItemSegment(const FItem& Item, FVector3& A, FVector3& B)
    {
        const bool bY = Item.Scale.Y > Item.Scale.X * 1.25f;
        const float Length = (bY ? Item.Scale.Y : Item.Scale.X) * 100.0f;
        const float Width = (bY ? Item.Scale.X : Item.Scale.Y) * 100.0f;
        if (Length < 1.0f || Length < Width * 1.25f) return false;
        const FVector3 D = Polar(std::cos(Item.Pitch * Pi / 180.0f) * Length * 0.5f, Item.Yaw + (bY ? 90.0f : 0.0f));
        const float Z = std::sin(Item.Pitch * Pi / 180.0f) * Length * 0.5f;
        A = {Item.Location.X - D.X, Item.Location.Y - D.Y, Item.Location.Z - Z};
        B = {Item.Location.X + D.X, Item.Location.Y + D.Y, Item.Location.Z + Z};
        return true;
    }

    inline float DistanceToItem(const FVector3& P, const FItem& Item)
    {
        FVector3 A, B;
        if (ItemSegment(Item, A, B)) return std::max(0.0f, ClosestSegment(P, A, B).Distance - (Item.Scale.Y > Item.Scale.X * 1.25f ? Item.Scale.X : Item.Scale.Y) * 50.0f);
        const float DX = std::abs(P.X - Item.Location.X), DY = std::abs(P.Y - Item.Location.Y);
        if (Item.Role == ERole::Plaza || Item.Role == ERole::DistrictPlaza)
        {
            return std::max(0.0f, Distance2D(P, Item.Location) - std::max(Item.Scale.X, Item.Scale.Y) * 50.0f);
        }
        return std::sqrt(std::max(0.0f, DX - Item.Scale.X * 50.0f) * std::max(0.0f, DX - Item.Scale.X * 50.0f) +
            std::max(0.0f, DY - Item.Scale.Y * 50.0f) * std::max(0.0f, DY - Item.Scale.Y * 50.0f));
    }

    inline bool IsTreeObstacle(ERole Role)
    {
        return Role == ERole::Road || Role == ERole::Rail || Role == ERole::Water || Role == ERole::CanalBank ||
            Role == ERole::Plaza || Role == ERole::DistrictPlaza || Role == ERole::CityWall || Role == ERole::CityGate ||
            Role == ERole::CityTower || Role == ERole::Tower || Role == ERole::TowerWall || Role == ERole::Well || Role == ERole::WellBase ||
            Role == ERole::Landmark || Role == ERole::Chapel || Role == ERole::Industrial || Role == ERole::Civic ||
            Role == ERole::Station || Role == ERole::MarketStall || Role == ERole::Vein || Role == ERole::Crane || Role == ERole::FireRedoubt || Role == ERole::Spire;
    }

    inline bool PathBlocked(const FSettings& S, const FVector3& P, float Extra)
    {
        if (HasStreets(S) && ClosestStreet(S, P).Distance < S.StreetWidth * 0.5f + Extra) return true;
        return HasStream(S) && ClosestPath(P, S.Stream).Distance < S.StreamWidth * 0.5f + S.StreamBankWidth + Extra;
    }

    inline FClosest ClosestProceduralRoad(const std::vector<FItem>& Items, const FVector3& P)
    {
        FClosest Result;
        for (const FItem& Item : Items)
        {
            if (Item.Role != ERole::Road || Item.bSplineGenerated) continue;
            FVector3 A, B;
            if (!ItemSegment(Item, A, B)) continue;
            const FClosest Candidate = ClosestSegment(P, A, B);
            if (Candidate.Distance < Result.Distance) Result = Candidate;
        }
        return Result;
    }

    inline bool HistoricalBlocked(const FSettings& S, const std::vector<FItem>& Items, const FVector3& P, float Clearance)
    {
        if (!S.bHistoricalLayout) return false;
        for (const FItem& Item : Items)
        {
            if (Item.Role != ERole::Road && Item.Role != ERole::Plaza && Item.Role != ERole::DistrictPlaza && Item.Role != ERole::Landmark && Item.Role != ERole::Chapel && Item.Role != ERole::Civic && Item.Role != ERole::Station) continue;
            if (Item.bSplineGenerated) continue;
            if (DistanceToItem(P, Item) < Clearance) return true;
        }
        return false;
    }

    inline void RelocateHouses(const FSettings& S, std::vector<FItem>& Items)
    {
        if (!HasStreets(S) && !HasStream(S) && !S.bHistoricalLayout) return;
        std::vector<FItem> HistoricalItems;
        if (S.bHistoricalLayout) for (const FItem& Item : Items)
        {
            if (Item.Role == ERole::Road || Item.Role == ERole::Plaza || Item.Role == ERole::DistrictPlaza || Item.Role == ERole::Landmark || Item.Role == ERole::Chapel || Item.Role == ERole::Civic || Item.Role == ERole::Station) HistoricalItems.push_back(Item);
        }
        std::vector<std::size_t> Primaries;
        for (std::size_t Index = 0; Index < Items.size(); ++Index) if (IsPrimaryHouse(Items[Index].Role) && Items[Index].HouseIndex >= 0) Primaries.push_back(Index);
        std::vector<FVector3> Anchors;
        for (std::size_t Index : Primaries) Anchors.push_back(Items[Index].HouseAnchor);
        for (std::size_t P = 0; P < Primaries.size(); ++P)
        {
            const FItem& Primary = Items[Primaries[P]];
            const FVector3 Original = Primary.HouseAnchor;
            const float Footprint = std::max(Primary.Scale.X, Primary.Scale.Y) * (Primary.Role == ERole::House ? 400.0f : 100.0f);
            const float Clearance = Footprint * 0.5f + S.HousePathClearance;
            const bool bBlocked = PathBlocked(S, Original, Clearance) || HistoricalBlocked(S, HistoricalItems, Original, Clearance);
            const FClosest Street = ClosestStreet(S, Original);
            const FClosest Stream = HasStream(S) ? ClosestPath(Original, S.Stream) : FClosest{};
            const FClosest Procedural = S.bHistoricalLayout ? ClosestProceduralRoad(HistoricalItems, Original) : FClosest{};
            const FClosest Closest = Street.Distance < Stream.Distance ? (Street.Distance < Procedural.Distance ? Street : Procedural) : (Stream.Distance < Procedural.Distance ? Stream : Procedural);
            if (!bBlocked)
            {
                if (S.bHistoricalLayout && S.bAlignHousesToStreets && Procedural.Distance < S.StreetWidth * 0.5f + 1200.0f)
                {
                    const float Facing = Degrees(std::atan2(Procedural.Point.Y - Original.Y, Procedural.Point.X - Original.X));
                    const float DeltaYaw = Facing - Primary.Yaw;
                    for (FItem& Item : Items) if (Item.HouseIndex == Primary.HouseIndex)
                    {
                        Item.Location = Add(Original, RotateLocal(Subtract(Item.Location, Original), DeltaYaw));
                        Item.Yaw += DeltaYaw;
                    }
                }
                continue;
            }
            const float BaseAngle = Degrees(std::atan2(Closest.Direction.Y, Closest.Direction.X));
            FVector3 Best = Original;
            float BestScore = std::numeric_limits<float>::max();
            for (int Ring = 1; Ring <= 12; ++Ring)
            {
                const float Distance = Clearance + static_cast<float>(Ring) * std::max(120.0f, Footprint * 0.35f);
                for (int AngleIndex = 0; AngleIndex < 16; ++AngleIndex)
                {
                    const float Angle = BaseAngle + 90.0f + static_cast<float>(AngleIndex) * 22.5f;
                    const FVector3 Offset = Polar(Distance, Angle);
                    const FVector3 Candidate{Original.X + Offset.X, Original.Y + Offset.Y, Original.Z};
                    if (PathBlocked(S, Candidate, Clearance) || HistoricalBlocked(S, HistoricalItems, Candidate, Clearance)) continue;
                    bool bOccupied = false;
                    for (std::size_t Other = 0; Other < Anchors.size(); ++Other)
                    {
                        if (Other != P && Distance2D(Candidate, Anchors[Other]) < Footprint + 60.0f) { bOccupied = true; break; }
                    }
                    if (bOccupied) continue;
                    const float Score = Distance2D(Candidate, Original);
                    if (Score < BestScore) { BestScore = Score; Best = Candidate; }
                }
                if (BestScore < std::numeric_limits<float>::max()) break;
            }
            if (BestScore == std::numeric_limits<float>::max()) continue;
            Anchors[P] = Best;
            float DeltaYaw = 0.0f;
            if (S.bAlignHousesToStreets && (HasStreets(S) || S.bHistoricalLayout))
            {
                const FClosest SplineRoad = ClosestStreet(S, Best);
                const FClosest ProceduralRoad = S.bHistoricalLayout ? ClosestProceduralRoad(HistoricalItems, Best) : FClosest{};
                const FClosest Road = SplineRoad.Distance < ProceduralRoad.Distance ? SplineRoad : ProceduralRoad;
                if (Road.Distance < S.StreetWidth * 0.5f + 1200.0f)
                {
                    const float Facing = Degrees(std::atan2(Road.Point.Y - Best.Y, Road.Point.X - Best.X));
                    DeltaYaw = Facing - Primary.Yaw;
                }
            }
            for (FItem& Item : Items)
            {
                if (Item.HouseIndex == Primary.HouseIndex)
                {
                    const FVector3 Local = Subtract(Item.Location, Original);
                    const FVector3 Rotated = RotateLocal(Local, DeltaYaw);
                    Item.Location = Add(Best, Rotated);
                    Item.HouseAnchor = Best;
                    Item.District = DistrictFor(S, Best);
                    Item.DistrictType = DistrictTypeFor(S, Item.District);
                    Item.Yaw += DeltaYaw;
                }
                else if (Item.Role == ERole::Stilt && Item.HouseIndex < 0 && Distance2D(Item.Location, Original) < Footprint * 0.65f)
                {
                    const FVector3 Local = Subtract(Item.Location, Original);
                    Item.Location = Add(Best, RotateLocal(Local, DeltaYaw));
                    Item.Yaw += DeltaYaw;
                }
            }
        }
    }

    inline void NormalizeHouseMeshes(const FSettings& S, std::vector<FItem>& Items)
    {
        std::vector<FItem> Primaries;
        std::vector<bool> Modular(static_cast<std::size_t>(std::max(0, S.HouseCount)), false);
        for (const FItem& Item : Items) if (Item.HouseIndex >= 0 && Item.HouseIndex < static_cast<int>(Modular.size()) && (Item.Role == ERole::HouseFloor || Item.Role == ERole::HouseRoof)) Modular[Item.HouseIndex] = true;
        for (const FItem& Item : Items)
        {
            if (!IsPrimaryHouse(Item.Role) || Item.HouseIndex < 0) continue;
            const bool bWhole = HasWholeHouse(S, Item.HouseIndex, Item.District) || S.bHouseFloorWhole;
            const bool bHasModular = Item.HouseIndex < static_cast<int>(Modular.size()) && Modular[Item.HouseIndex];
            const bool bDistrictWhole = HasDistrictHouseMesh(S, Item.District);
            const bool bDistrictParts = Item.Role == ERole::House && bDistrictWhole && bHasModular;
            const bool bMissingFloors = Item.Role == ERole::House && !bDistrictWhole && S.bHouseFloorWhole && FloorsFor(S) > 1 && !bHasModular;
            if ((Item.Role == ERole::House && (!bWhole || bDistrictParts || bMissingFloors)) || (Item.Role == ERole::Wall && bDistrictWhole)) Primaries.push_back(Item);
        }
        for (const FItem& Primary : Primaries)
        {
            const int Index = Primary.HouseIndex;
            Items.erase(std::remove_if(Items.begin(), Items.end(), [Index](const FItem& Item) { return Item.HouseIndex == Index; }), Items.end());
            const float Scale = Primary.Role == ERole::House ? Primary.Scale.X : Primary.Scale.X / 4.0f;
            const FPlot Plot{Primary.HouseAnchor, Primary.Yaw, Scale, Primary.District};
            int Serial = 0;
            BuildHouse(S, Plot, Index, [&](ERole Role, const FVector3& Location, const FVector3& ItemScale, float Pitch, float Yaw, float Roll, int District, int HouseIndex, const FVector3& Anchor)
            {
                FItem Item{Role, Location, ItemScale, Pitch, Yaw, Roll, PointSeed(S.Seed, 100000 + Index * 64 + Serial++), District, HouseIndex, Anchor};
                Item.DistrictType = DistrictTypeFor(S, District);
                Item.HouseVariant = HouseVariantFor(S, Index, District);
                Items.push_back(Item);
            }, Primary.District);
        }
    }

    inline bool TreeBlocked(const FSettings& S, const std::vector<FItem>& Items, const FVector3& P, float Clearance)
    {
        if (PathBlocked(S, P, Clearance)) return true;
        for (const FItem& Item : Items)
        {
            if (IsPrimaryHouse(Item.Role))
            {
                if (Distance2D(P, Item.HouseAnchor) < Clearance + std::max(Item.Scale.X, Item.Scale.Y) * (Item.Role == ERole::House ? 200.0f : 50.0f)) return true;
            }
            else if (IsTreeObstacle(Item.Role) && DistanceToItem(P, Item) < Clearance) return true;
        }
        return false;
    }

    inline void RelocateTrees(const FSettings& S, std::vector<FItem>& Items)
    {
        const bool bHistorical = S.bHistoricalLayout || IsLargeCity(S);
        if (!bHistorical && !HasStreets(S) && !HasStream(S)) return;
        std::vector<std::size_t> Roots;
        for (std::size_t Index = 0; Index < Items.size(); ++Index) if (IsTreeRoot(Items[Index].Role)) Roots.push_back(Index);
        std::vector<FVector3> Placed;
        std::vector<FVector3> Remove;
        for (std::size_t Tree = 0; Tree < Roots.size(); ++Tree)
        {
            const std::size_t RootIndex = Roots[Tree];
            const FItem Root = Items[RootIndex];
            const FVector3 Original = Root.Location;
            const float Clearance = 160.0f * S.TreeScale;
            const bool bInterior = bHistorical && (Tree % (IsLargeCity(S) ? 4 : 3) == 0) && !IsPristanLarge(S.Format);
            const float ClusterAngles[] = {35.0f, 155.0f, 275.0f};
            const float Cluster = ClusterAngles[(Tree / (bInterior ? 3 : 1)) % 3];
            const float Jitter = (Unit(S.Seed, 18000 + static_cast<int>(Tree)) - 0.5f) * S.Radius * 0.06f;
            FVector3 Candidate = Original;
            if (bHistorical)
            {
                if (bInterior) Candidate = Polar(S.Radius * 0.86f + Jitter, Cluster + (Unit(S.Seed, 19000 + static_cast<int>(Tree)) - 0.5f) * 30.0f);
                else if (IsWaltLarge(S.Format) && IsLargeCity(S)) Candidate = WaltPoint(S.Radius * 1.12f + Jitter, Cluster + (Unit(S.Seed, 19000 + static_cast<int>(Tree)) - 0.5f) * 18.0f);
                else if (IsPristanLarge(S.Format) && IsLargeCity(S)) Candidate = HarborPoint(S.Radius, 1.10f, -85.0f + 170.0f * (static_cast<float>(Tree) + 0.5f) / static_cast<float>(Roots.size()));
                else Candidate = Polar(S.Radius * 1.10f + Jitter, Cluster + (Unit(S.Seed, 19000 + static_cast<int>(Tree)) - 0.5f) * 22.0f);
            }
            bool bFound = false;
            for (int Attempt = 0; Attempt < 36; ++Attempt)
            {
                FVector3 Test = Candidate;
                if (Attempt > 0)
                {
                    const float Radius = S.Radius * (0.02f + 0.04f * static_cast<float>(Attempt / 8));
                    const FVector3 Offset = Polar(Radius, 45.0f * static_cast<float>(Attempt % 8));
                    Test = Add(Candidate, Offset);
                }
                if (TreeBlocked(S, Items, Test, Clearance)) continue;
                bool bOverlap = false;
                for (const FVector3& Other : Placed) if (Distance2D(Test, Other) < 280.0f * S.TreeScale) { bOverlap = true; break; }
                if (bOverlap) continue;
                Candidate = Test; bFound = true; break;
            }
            if (!bFound)
            {
                if (PathBlocked(S, Original, Clearance) || (bHistorical && TreeBlocked(S, Items, Original, Clearance))) Remove.push_back(Original);
                Candidate = Original;
            }
            Placed.push_back(Candidate);
            const FVector3 Delta{Candidate.X - Original.X, Candidate.Y - Original.Y, 0.0f};
            for (FItem& Item : Items)
            {
                if (IsTreePart(Item.Role) && Distance2D(Item.Location, Original) < 1.0f) Item.Location = Add(Item.Location, Delta);
            }
        }
        if (!Remove.empty()) Items.erase(std::remove_if(Items.begin(), Items.end(), [&](const FItem& Item)
        {
            if (!IsTreePart(Item.Role)) return false;
            for (const FVector3& P : Remove) if (Distance2D(Item.Location, P) < 1.0f) return true;
            return false;
        }), Items.end());
    }

    inline FItem PathItem(const FSettings& S, ERole Role, const FVector3& A, const FVector3& B, float Width, float Height, int Serial, float ZOffset = 0.0f)
    {
        const float DX = B.X - A.X, DY = B.Y - A.Y, DZ = B.Z - A.Z;
        const float Horizontal = std::sqrt(DX * DX + DY * DY);
        const float Length = std::sqrt(DX * DX + DY * DY + DZ * DZ);
        const FVector3 Center = Lerp(A, B, 0.5f);
        FItem Item{Role, {Center.X, Center.Y, Center.Z + ZOffset}, {Length / 100.0f, Width / 100.0f, Height / 100.0f}, Degrees(std::atan2(DZ, Horizontal)), Degrees(std::atan2(DY, DX)), 0.0f, PointSeed(S.Seed, Serial), DistrictFor(S, Center), -1, {}, 0, EDistrictType::Residential, false};
        Item.bSplineGenerated = true;
        Item.SplineOffset = ZOffset;
        return Item;
    }

    inline bool Intersection(const FVector3& A, const FVector3& B, const FVector3& C, const FVector3& D, FVector3& Out)
    {
        const float RX = B.X - A.X, RY = B.Y - A.Y, SX = D.X - C.X, SY = D.Y - C.Y;
        const float Den = RX * SY - RY * SX;
        if (std::abs(Den) < 0.0001f) return false;
        const float QX = C.X - A.X, QY = C.Y - A.Y;
        const float T = (QX * SY - QY * SX) / Den;
        const float U = (QX * RY - QY * RX) / Den;
        if (T < 0.0f || T > 1.0f || U < 0.0f || U > 1.0f) return false;
        Out = Lerp(A, B, T);
        Out.Z = std::max(Out.Z, Lerp(C, D, U).Z);
        return true;
    }

    inline void AppendSplines(const FSettings& S, std::vector<FItem>& Items)
    {
        std::vector<std::pair<FVector3, FVector3>> Roads;
        if (HasStreets(S))
        {
            int PathIndex = 0;
            for (const FPath& Path : S.Streets)
            {
                if (!ValidPath(Path)) { ++PathIndex; continue; }
                const std::size_t Count = Path.bClosed ? Path.Points.size() : Path.Points.size() - 1;
                for (std::size_t Index = 0; Index < Count; ++Index)
                {
                    const FVector3& A = Path.Points[Index]; const FVector3& B = Path.Points[(Index + 1) % Path.Points.size()];
                    if (Distance2D(A, B) < 1.0f) continue;
                    Items.push_back(PathItem(S, ERole::Road, A, B, S.StreetWidth, 10.0f, 200000 + PathIndex * 4096 + static_cast<int>(Index), 3.0f));
                    Roads.push_back({A, B});
                }
                ++PathIndex;
            }
        }
        if (HasStream(S))
        {
            const std::size_t Count = S.Stream.bClosed ? S.Stream.Points.size() : S.Stream.Points.size() - 1;
            for (std::size_t Index = 0; Index < Count; ++Index)
            {
                const FVector3& A = S.Stream.Points[Index]; const FVector3& B = S.Stream.Points[(Index + 1) % S.Stream.Points.size()];
                if (Distance2D(A, B) < 1.0f) continue;
                Items.push_back(PathItem(S, ERole::Water, A, B, S.StreamWidth, 8.0f, 220000 + static_cast<int>(Index), 2.0f));
                const float Angle = Degrees(std::atan2(B.Y - A.Y, B.X - A.X));
                for (int Side = -1; Side <= 1; Side += 2)
                {
                    const FVector3 Offset = Polar(S.StreamWidth * 0.5f + S.StreamBankWidth * 0.5f, Angle + 90.0f * static_cast<float>(Side));
                    Items.push_back(PathItem(S, ERole::CanalBank, Add(A, Offset), Add(B, Offset), S.StreamBankWidth, 18.0f, 230000 + static_cast<int>(Index) * 2 + (Side + 1) / 2, 4.0f));
                }
            }
            if (S.bStreamBridges && S.bRoads)
            {
                for (const FItem& Item : Items)
                {
                    if (Item.Role == ERole::Road && !Item.bSplineGenerated)
                    {
                        FVector3 A, B;
                        if (ItemSegment(Item, A, B)) Roads.push_back({A, B});
                    }
                }
                std::vector<FVector3> Crossings;
                for (std::size_t Index = 0; Index < Count; ++Index)
                {
                    const FVector3& A = S.Stream.Points[Index]; const FVector3& B = S.Stream.Points[(Index + 1) % S.Stream.Points.size()];
                    for (const auto& Road : Roads)
                    {
                        FVector3 P;
                        if (!Intersection(A, B, Road.first, Road.second, P)) continue;
                        bool bDuplicate = false;
                        for (const FVector3& Other : Crossings) if (Distance2D(P, Other) < 250.0f) { bDuplicate = true; break; }
                        if (bDuplicate) continue;
                        Crossings.push_back(P);
                        const FVector3 D = Polar(S.StreamWidth * 0.5f + 150.0f, Degrees(std::atan2(B.Y - A.Y, B.X - A.X)) + 90.0f);
                        const FVector3 Start{P.X - D.X, P.Y - D.Y, P.Z};
                        const FVector3 End{P.X + D.X, P.Y + D.Y, P.Z};
                        Items.push_back(PathItem(S, ERole::Bridge, Start, End, S.StreetWidth * 1.1f, 30.0f, 240000 + static_cast<int>(Crossings.size()), 35.0f));
                    }
                }
            }
        }
    }

    inline void SplitTerrainSegments(const FSettings& S, std::vector<FItem>& Items)
    {
        if (S.LandscapeMode == ELandscapeMode::None) return;
        std::vector<FItem> Out;
        Out.reserve(Items.size());
        for (const FItem& Item : Items)
        {
            if (Item.bSplineGenerated || (Item.Role != ERole::Road && Item.Role != ERole::Rail && Item.Role != ERole::CanalBank)) { Out.push_back(Item); continue; }
            FVector3 A, B;
            if (!ItemSegment(Item, A, B)) { Out.push_back(Item); continue; }
            const float Length = Distance2D(A, B);
            if (Length <= S.SplineSampleStep * 1.5f) { Out.push_back(Item); continue; }
            const int Parts = ClampInt(static_cast<int>(std::ceil(Length / S.SplineSampleStep)), 1, 2048);
            const float Width = (Item.Scale.Y > Item.Scale.X * 1.25f ? Item.Scale.X : Item.Scale.Y) * 100.0f;
            for (int Part = 0; Part < Parts; ++Part)
            {
                FItem Segment = PathItem(S, Item.Role, Lerp(A, B, static_cast<float>(Part) / static_cast<float>(Parts)), Lerp(A, B, static_cast<float>(Part + 1) / static_cast<float>(Parts)), Width, Item.Scale.Z * 100.0f, Item.Seed + Part);
                Segment.District = Item.District;
                Segment.Roll = Item.Roll;
                Segment.bSplineGenerated = false;
                Out.push_back(Segment);
            }
        }
        Items.swap(Out);
    }

    inline void ApplyEnvironment(const FSettings& S, std::vector<FItem>& Items)
    {
        if (S.bReplaceProceduralRoads && HasStreets(S)) Items.erase(std::remove_if(Items.begin(), Items.end(), [](const FItem& Item) { return Item.Role == ERole::Road; }), Items.end());
        if (S.bReplaceProceduralWater && HasStream(S)) Items.erase(std::remove_if(Items.begin(), Items.end(), [](const FItem& Item) { return Item.Role == ERole::Water || Item.Role == ERole::CanalBank || Item.Role == ERole::Bridge; }), Items.end());
        if (S.LandscapeMode != ELandscapeMode::None && S.bHideGroundOnLandscape) Items.erase(std::remove_if(Items.begin(), Items.end(), [](const FItem& Item) { return Item.Role == ERole::Ground || Item.Role == ERole::DistrictGround; }), Items.end());
        for (FItem& Item : Items)
        {
            Item.DistrictType = DistrictTypeFor(S, Item.District);
            if (Item.HouseIndex >= 0) Item.HouseVariant = HouseVariantFor(S, Item.HouseIndex, Item.District);
        }
        RelocateHouses(S, Items);
        NormalizeHouseMeshes(S, Items);
        for (FItem& Item : Items) if (Item.HouseIndex >= 0) Item.HouseVariant = HouseVariantFor(S, Item.HouseIndex, Item.District);
        RelocateTrees(S, Items);
        AppendSplines(S, Items);
        SplitTerrainSegments(S, Items);
        for (FItem& Item : Items) if (Item.bSplineGenerated) Item.DistrictType = DistrictTypeFor(S, Item.District);
    }

    inline bool IsTerrainSegment(ERole Role)
    {
        return Role == ERole::Road || Role == ERole::Rail || Role == ERole::CanalBank || Role == ERole::Water || Role == ERole::Bridge;
    }

    inline void NormalizeSegment(FItem& Item)
    {
        if (Item.Scale.Y > Item.Scale.X * 1.25f)
        {
            const float X = Item.Scale.X;
            Item.Scale.X = Item.Scale.Y;
            Item.Scale.Y = X;
            Item.Yaw += 90.0f;
        }
    }

    // Samples are in layout-local coordinates; they return terrain height relative to the layout origin.
    template <typename TSample>
    inline void ProjectTerrain(const FSettings& S, std::vector<FItem>& Items, TSample&& Sample)
    {
        if (S.LandscapeMode == ELandscapeMode::None) return;
        std::map<std::pair<float, float>, std::pair<bool, float>> Heights;
        const auto SampleCached = [&](float X, float Y, float& Z)
        {
            if (!std::isfinite(X) || !std::isfinite(Y)) return false;
            const auto Key = std::make_pair(X, Y);
            const auto Found = Heights.find(Key);
            if (Found != Heights.end()) { Z = Found->second.second; return Found->second.first; }
            const bool bFound = Sample(X, Y, Z);
            Heights.emplace(Key, std::make_pair(bFound, Z));
            return bFound;
        };
        const auto Height = [&](const FVector3& P, float& Z) { return SampleCached(P.X, P.Y, Z); };
        for (FItem& Item : Items)
        {
            if (IsTerrainSegment(Item.Role))
            {
                FVector3 A, B;
                if (ItemSegment(Item, A, B))
                {
                    NormalizeSegment(Item);
                    float HA = 0.0f, HB = 0.0f;
                    if (Height(A, HA) && Height(B, HB))
                    {
                        if (Item.bSplineGenerated) Item.Location.Z = (HA + HB) * 0.5f + S.LandscapeOffset + Item.SplineOffset;
                        else Item.Location.Z += (HA + HB) * 0.5f + S.LandscapeOffset;
                        if (S.LandscapeMode == ELandscapeMode::Snap && Item.bSplineGenerated) Item.Pitch = 0.0f;
                        if (S.LandscapeMode == ELandscapeMode::Conform)
                        {
                            const float Horizontal = Distance2D(A, B);
                            if (Horizontal > 0.01f)
                            {
                                const float OriginalSlope = Item.bSplineGenerated ? 0.0f : (B.Z - A.Z) / Horizontal;
                                const float Slope = (HB - HA) / Horizontal + OriginalSlope;
                                Item.Pitch = Degrees(std::atan(Slope));
                                const float Rise = HB - HA + (Item.bSplineGenerated ? 0.0f : B.Z - A.Z);
                                Item.Scale.X = std::sqrt(Horizontal * Horizontal + Rise * Rise) / 100.0f;
                            }
                        }
                    }
                }
                else
                {
                    float Z = 0.0f;
                    if (Height(Item.Location, Z)) Item.Location.Z = Item.bSplineGenerated ? Z + S.LandscapeOffset + Item.SplineOffset : Item.Location.Z + Z + S.LandscapeOffset;
                }
                continue;
            }
            const bool bHouse = Item.HouseIndex >= 0;
            const FVector3 Anchor = bHouse ? Item.HouseAnchor : Item.Location;
            float Z = 0.0f;
            if (!Height(Anchor, Z)) continue;
            Item.Location.Z += Z + S.LandscapeOffset;
            if (bHouse) Item.HouseAnchor.Z += Z + S.LandscapeOffset;
            if (S.LandscapeMode == ELandscapeMode::Conform && bHouse)
            {
                const float Step = S.LandscapeSampleStep;
                float XM = 0.0f, XP = 0.0f, YM = 0.0f, YP = 0.0f;
                if (SampleCached(Anchor.X - Step, Anchor.Y, XM) && SampleCached(Anchor.X + Step, Anchor.Y, XP) && SampleCached(Anchor.X, Anchor.Y - Step, YM) && SampleCached(Anchor.X, Anchor.Y + Step, YP))
                {
                    const float DX = (XP - XM) / (2.0f * Step), DY = (YP - YM) / (2.0f * Step);
                    const float Magnitude = std::sqrt(DX * DX + DY * DY);
                    if (Degrees(std::atan(Magnitude)) <= S.MaxSlopeDegrees)
                    {
                        Item.TerrainNormal = {-DX, -DY, 1.0f};
                        const float Length = std::sqrt(1.0f + Magnitude * Magnitude);
                        Item.TerrainNormal.X /= Length; Item.TerrainNormal.Y /= Length; Item.TerrainNormal.Z /= Length;
                        Item.Location.Z += DX * (Item.Location.X - Anchor.X) + DY * (Item.Location.Y - Anchor.Y);
                    }
                }
            }
        }
    }

    struct FTerrainIndex
    {
        float CellSize = 1000.0f;
        std::map<std::pair<int, int>, std::vector<std::size_t>> Items;
        std::map<std::pair<int, int>, std::vector<std::size_t>> StreamSegments;
        std::vector<std::pair<FVector3, FVector3>> Stream;

        FTerrainIndex(const FSettings& S, const std::vector<FItem>& InItems)
        {
            CellSize = std::max(400.0f, S.DeformationBlendWidth + std::max(S.BuildingPadRadius + 400.0f, S.StreamWidth * 0.5f + S.StreamBankWidth));
            const auto Add = [&](std::map<std::pair<int, int>, std::vector<std::size_t>>& Map, std::size_t Index, const FVector3& A, const FVector3& B, float Padding)
            {
                const int X0 = static_cast<int>(std::floor((std::min(A.X, B.X) - Padding) / CellSize));
                const int X1 = static_cast<int>(std::floor((std::max(A.X, B.X) + Padding) / CellSize));
                const int Y0 = static_cast<int>(std::floor((std::min(A.Y, B.Y) - Padding) / CellSize));
                const int Y1 = static_cast<int>(std::floor((std::max(A.Y, B.Y) + Padding) / CellSize));
                if (static_cast<long long>(X1 - X0 + 1) * static_cast<long long>(Y1 - Y0 + 1) > 100000) return;
                for (int X = X0; X <= X1; ++X) for (int Y = Y0; Y <= Y1; ++Y) Map[{X, Y}].push_back(Index);
            };
            for (std::size_t Index = 0; Index < InItems.size(); ++Index)
            {
                const FItem& Item = InItems[Index];
                if (Item.Role == ERole::Road)
                {
                    FVector3 A, B;
                    if (ItemSegment(Item, A, B)) Add(Items, Index, A, B, (Item.Scale.Y > Item.Scale.X * 1.25f ? Item.Scale.X : Item.Scale.Y) * 50.0f + S.DeformationBlendWidth);
                }
                else if (IsPrimaryHouse(Item.Role) && Item.HouseIndex >= 0)
                {
                    const float Radius = std::max(Item.Scale.X, Item.Scale.Y) * (Item.Role == ERole::House ? 200.0f : 50.0f) + S.BuildingPadRadius + S.DeformationBlendWidth;
                    Add(Items, Index, Item.HouseAnchor, Item.HouseAnchor, Radius);
                }
            }
            if (HasStream(S))
            {
                const std::size_t Count = S.Stream.bClosed ? S.Stream.Points.size() : S.Stream.Points.size() - 1;
                for (std::size_t Index = 0; Index < Count; ++Index)
                {
                    const FVector3& A = S.Stream.Points[Index]; const FVector3& B = S.Stream.Points[(Index + 1) % S.Stream.Points.size()];
                    Stream.push_back({A, B});
                    Add(StreamSegments, Stream.size() - 1, A, B, S.StreamWidth * 0.5f + S.DeformationBlendWidth);
                }
            }
        }

        std::pair<int, int> Key(const FVector3& P) const { return {static_cast<int>(std::floor(P.X / CellSize)), static_cast<int>(std::floor(P.Y / CellSize))}; }
        const std::vector<std::size_t>* At(const FVector3& P) const { const auto Found = Items.find(Key(P)); return Found == Items.end() ? nullptr : &Found->second; }
        FClosest ClosestStream(const FVector3& P) const
        {
            FClosest Result;
            const auto Found = StreamSegments.find(Key(P));
            if (Found == StreamSegments.end()) return Result;
            for (std::size_t Index : Found->second)
            {
                FClosest Candidate = ClosestSegment(P, Stream[Index].first, Stream[Index].second);
                if (Candidate.Distance < Result.Distance) { Candidate.Segment = static_cast<int>(Index); Result = Candidate; }
            }
            return Result;
        }
    };

    struct FTerrainInfluence
    {
        float Weight = 0.0f;
        float Target = 0.0f;
        int Priority = 0;
    };

    template <typename TSample>
    inline FTerrainInfluence EvaluateTerrain(const FSettings& S, const std::vector<FItem>& Items, const FVector3& P, TSample&& Sample, float OriginHeight, const FTerrainIndex* Index = nullptr)
    {
        FTerrainInfluence Result;
        float Total = 0.0f, WeightedTarget = 0.0f;
        const auto Apply = [&](float Weight, float Target, int Priority)
        {
            if (Weight <= 0.0f) return;
            const float Contribution = Weight * (Priority >= 4 ? 2.0f : 1.0f);
            WeightedTarget += Contribution * Target;
            Total += Contribution;
            Result.Weight = std::max(Result.Weight, Weight);
            Result.Priority = std::max(Result.Priority, Priority);
            Result.Target = WeightedTarget / Total;
        };
        if (S.DeformationMode == EDeformationMode::FlattenSettlement)
        {
            const float Radius = std::sqrt(P.X * P.X + (IsWaltLarge(S.Format) ? P.Y * P.Y / (WaltAspect * WaltAspect) : P.Y * P.Y));
            Apply(SmoothStep(S.Radius, S.Radius + S.DeformationBlendWidth, Radius), OriginHeight + S.FlattenHeightOffset, 1);
            return Result;
        }
        const bool bRoads = S.DeformationMode == EDeformationMode::Roads || S.DeformationMode == EDeformationMode::RoadsAndStream || S.DeformationMode == EDeformationMode::RoadsPadsAndStream;
        const bool bPads = S.DeformationMode == EDeformationMode::BuildingPads || S.DeformationMode == EDeformationMode::RoadsPadsAndStream;
        const bool bStream = S.DeformationMode == EDeformationMode::RoadsAndStream || S.DeformationMode == EDeformationMode::RoadsPadsAndStream || S.DeformationMode == EDeformationMode::StreamOnly;
        if (bStream && HasStream(S))
        {
            const FClosest Closest = Index ? Index->ClosestStream(P) : ClosestPath(P, S.Stream);
            if (Closest.Segment >= 0)
            {
                const float Weight = SmoothStep(S.StreamWidth * 0.5f, S.StreamWidth * 0.5f + S.DeformationBlendWidth, Closest.Distance);
                Apply(Weight, Sample(P.X, P.Y) - S.StreamDepth, 2);
            }
        }
        const std::vector<std::size_t>* Candidates = Index ? Index->At(P) : nullptr;
        if (Index && !Candidates) return Result;
        const std::size_t Count = Index ? Candidates->size() : Items.size();
        for (std::size_t Position = 0; Position < Count; ++Position)
        {
            const FItem& Item = Items[Index ? (*Candidates)[Position] : Position];
            if (bRoads && Item.Role == ERole::Road)
            {
                FVector3 A, B;
                if (!ItemSegment(Item, A, B)) continue;
                const FClosest Closest = ClosestSegment(P, A, B);
                const float Width = (Item.Scale.Y > Item.Scale.X * 1.25f ? Item.Scale.X : Item.Scale.Y) * 50.0f;
                const float Weight = SmoothStep(Width, Width + S.DeformationBlendWidth, Closest.Distance);
                if (Weight <= 0.0f) continue;
                const float HA = Sample(A.X, A.Y), HB = Sample(B.X, B.Y);
                Apply(Weight, HA + (HB - HA) * Closest.T + S.LandscapeOffset, 3);
            }
            else if (bPads && IsPrimaryHouse(Item.Role) && Item.HouseIndex >= 0)
            {
                const FVector3 Local = RotateLocal(Subtract(P, Item.HouseAnchor), -Item.Yaw);
                const float Width = Item.Role == ERole::House ? 400.0f * Item.Scale.X : Item.Scale.X * 100.0f;
                const float Depth = Item.Role == ERole::House ? 350.0f * Item.Scale.Y : Item.Scale.Y * 100.0f;
                const float DX = std::max(0.0f, std::abs(Local.X) - Width * 0.5f);
                const float DY = std::max(0.0f, std::abs(Local.Y) - Depth * 0.5f);
                const float Distance = std::sqrt(DX * DX + DY * DY);
                const float Weight = SmoothStep(S.BuildingPadRadius, S.BuildingPadRadius + S.DeformationBlendWidth, Distance);
                if (Weight <= 0.0f) continue;
                Apply(Weight, Sample(Item.HouseAnchor.X, Item.HouseAnchor.Y) + S.LandscapeOffset, 4);
            }
        }
        return Result;
    }
}
