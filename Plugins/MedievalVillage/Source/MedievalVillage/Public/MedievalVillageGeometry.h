#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

// Shared by the editor asset builder and the standalone geometry tests. The meshes are
// authored in a 100 cm cube, with +X forward and +Z up, so PCG can instance and scale them.
namespace MedievalVillage::Geometry
{
    enum class EMaterial : std::uint8_t
    {
        Plaster, Roof, Wood, Stone, Ground, Road, Leaves, Water, Metal, Vein, Window,
        WarmGlass, Fabric, Brass, Slate, Count
    };

    enum class EMesh : std::uint8_t
    {
        ShellMedieval, ShellTimber, ShellGothic, ShellSteampunk,
        SideMedieval, SideTimber, SideGothic, SideSteampunk,
        FacadeMedievalGround, FacadeMedievalUpper, FacadeTimberGround, FacadeTimberUpper,
        FacadeGothicGround, FacadeGothicUpper, FacadeSteampunkGround, FacadeSteampunkUpper,
        RoofTile, RoofSlate, Gable, Window, Door, Foundation, Floor, Ceiling, Stair, Partition,
        Table, Chair, Bed, Hearth, Chimney, Sign, Awning, Balcony, Lantern, Bench, Banner, Paving, Plaza,
        Market, Crate, Barrel, Gate, TowerWall, TowerWhole, TowerRoof, Chapel, Civic, Industrial, Count
    };

    // The first material slot is the dominant material. The PCG node can override it without
    // flattening the remaining slots of a generated multi-material mesh.
    inline EMaterial PrimaryMaterial(EMesh Mesh)
    {
        switch (Mesh)
        {
            case EMesh::ShellMedieval: case EMesh::ShellTimber: return EMaterial::Wood;
            case EMesh::ShellGothic: return EMaterial::Stone;
            case EMesh::ShellSteampunk: case EMesh::SideSteampunk: case EMesh::FacadeSteampunkGround: case EMesh::FacadeSteampunkUpper: return EMaterial::Brass;
            case EMesh::SideMedieval: case EMesh::SideTimber: case EMesh::FacadeMedievalGround: case EMesh::FacadeMedievalUpper:
            case EMesh::FacadeTimberGround: case EMesh::FacadeTimberUpper: case EMesh::Gable: case EMesh::Partition: return EMaterial::Plaster;
            case EMesh::SideGothic: case EMesh::FacadeGothicGround: case EMesh::FacadeGothicUpper: case EMesh::Foundation:
            case EMesh::Hearth: case EMesh::Chimney: case EMesh::Gate: case EMesh::TowerWall: case EMesh::TowerWhole:
            case EMesh::Chapel: case EMesh::Civic: return EMaterial::Stone;
            case EMesh::RoofTile: return EMaterial::Roof;
            case EMesh::RoofSlate: case EMesh::TowerRoof: return EMaterial::Slate;
            case EMesh::Window: case EMesh::Lantern: return EMaterial::WarmGlass;
            case EMesh::Door: case EMesh::Floor: case EMesh::Ceiling: case EMesh::Stair: case EMesh::Table: case EMesh::Chair:
            case EMesh::Bench: case EMesh::Crate: case EMesh::Barrel: return EMaterial::Wood;
            case EMesh::Bed: case EMesh::Sign: case EMesh::Awning: case EMesh::Banner: case EMesh::Market: return EMaterial::Fabric;
            case EMesh::Balcony: case EMesh::Industrial: return EMaterial::Metal;
            case EMesh::Paving: case EMesh::Plaza: return EMaterial::Road;
            default: return EMaterial::Stone;
        }
    }

    struct FPoint
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };

    struct FFace
    {
        std::array<int, 4> Vertices{};
        int Count = 4;
        EMaterial Material = EMaterial::Stone;
        bool bSmooth = false;
    };

    struct FMesh
    {
        std::vector<FPoint> Vertices;
        std::vector<FFace> Faces;
    };

    inline const char* MaterialName(EMaterial Material)
    {
        switch (Material)
        {
            case EMaterial::Plaster: return "Plaster"; case EMaterial::Roof: return "Roof"; case EMaterial::Wood: return "Wood";
            case EMaterial::Stone: return "Stone"; case EMaterial::Ground: return "Ground"; case EMaterial::Road: return "Road";
            case EMaterial::Leaves: return "Leaves"; case EMaterial::Water: return "Water"; case EMaterial::Metal: return "Metal";
            case EMaterial::Vein: return "Vein"; case EMaterial::Window: return "Window"; case EMaterial::WarmGlass: return "WarmGlass";
            case EMaterial::Fabric: return "Fabric"; case EMaterial::Brass: return "Brass"; case EMaterial::Slate: return "Slate";
            default: return "Unknown";
        }
    }

    inline const char* MeshName(EMesh Mesh)
    {
        switch (Mesh)
        {
            case EMesh::ShellMedieval: return "ShellMedieval"; case EMesh::ShellTimber: return "ShellTimber";
            case EMesh::ShellGothic: return "ShellGothic"; case EMesh::ShellSteampunk: return "ShellSteampunk";
            case EMesh::SideMedieval: return "SideMedieval"; case EMesh::SideTimber: return "SideTimber"; case EMesh::SideGothic: return "SideGothic"; case EMesh::SideSteampunk: return "SideSteampunk";
            case EMesh::FacadeMedievalGround: return "FacadeMedievalGround"; case EMesh::FacadeMedievalUpper: return "FacadeMedievalUpper";
            case EMesh::FacadeTimberGround: return "FacadeTimberGround"; case EMesh::FacadeTimberUpper: return "FacadeTimberUpper";
            case EMesh::FacadeGothicGround: return "FacadeGothicGround"; case EMesh::FacadeGothicUpper: return "FacadeGothicUpper";
            case EMesh::FacadeSteampunkGround: return "FacadeSteampunkGround"; case EMesh::FacadeSteampunkUpper: return "FacadeSteampunkUpper";
            case EMesh::RoofTile: return "RoofTile"; case EMesh::RoofSlate: return "RoofSlate"; case EMesh::Gable: return "Gable";
            case EMesh::Window: return "Window"; case EMesh::Door: return "Door"; case EMesh::Foundation: return "Foundation";
            case EMesh::Floor: return "Floor"; case EMesh::Ceiling: return "Ceiling"; case EMesh::Stair: return "Stair";
            case EMesh::Partition: return "Partition"; case EMesh::Table: return "Table"; case EMesh::Chair: return "Chair";
            case EMesh::Bed: return "Bed"; case EMesh::Hearth: return "Hearth"; case EMesh::Chimney: return "Chimney";
            case EMesh::Sign: return "Sign"; case EMesh::Awning: return "Awning"; case EMesh::Balcony: return "Balcony"; case EMesh::Lantern: return "Lantern";
            case EMesh::Bench: return "Bench"; case EMesh::Banner: return "Banner"; case EMesh::Paving: return "Paving";
            case EMesh::Plaza: return "Plaza"; case EMesh::Market: return "Market"; case EMesh::Crate: return "Crate";
            case EMesh::Barrel: return "Barrel"; case EMesh::Gate: return "Gate"; case EMesh::TowerWall: return "TowerWall";
            case EMesh::TowerWhole: return "TowerWhole"; case EMesh::TowerRoof: return "TowerRoof"; case EMesh::Chapel: return "Chapel";
            case EMesh::Civic: return "Civic"; case EMesh::Industrial: return "Industrial"; default: return "Unknown";
        }
    }

    struct FBuilder
    {
        FMesh Mesh;

        int Point(float X, float Y, float Z) { Mesh.Vertices.push_back({X, Y, Z}); return static_cast<int>(Mesh.Vertices.size()) - 1; }
        void Face(std::initializer_list<int> Vertices, EMaterial Material, bool bSmooth = false)
        {
            FFace Face; Face.Material = Material; Face.bSmooth = bSmooth; Face.Count = 0;
            for (int Vertex : Vertices) if (Face.Count < 4) Face.Vertices[Face.Count++] = Vertex;
            if (Face.Count >= 3) Mesh.Faces.push_back(Face);
        }
        void Quad(const FPoint& A, const FPoint& B, const FPoint& C, const FPoint& D, EMaterial Material, bool bSmooth = false)
        {
            Face({Point(A.X, A.Y, A.Z), Point(B.X, B.Y, B.Z), Point(C.X, C.Y, C.Z), Point(D.X, D.Y, D.Z)}, Material, bSmooth);
        }
        void Triangle(const FPoint& A, const FPoint& B, const FPoint& C, EMaterial Material)
        {
            Face({Point(A.X, A.Y, A.Z), Point(B.X, B.Y, B.Z), Point(C.X, C.Y, C.Z)}, Material);
        }
        void Box(float X0, float Y0, float Z0, float X1, float Y1, float Z1, EMaterial Material)
        {
            if (X1 - X0 < 0.001f || Y1 - Y0 < 0.001f || Z1 - Z0 < 0.001f) return;
            const int V[8] = {Point(X0,Y0,Z0), Point(X1,Y0,Z0), Point(X1,Y1,Z0), Point(X0,Y1,Z0), Point(X0,Y0,Z1), Point(X1,Y0,Z1), Point(X1,Y1,Z1), Point(X0,Y1,Z1)};
            const int Faces[6][4] = {{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
            for (const auto& F : Faces) Face({V[F[0]],V[F[1]],V[F[2]],V[F[3]]}, Material);
        }
        void TaperedBox(float X0, float Y0, float Z0, float X1, float Y1, float Z1, float Inset, EMaterial Material)
        {
            const int V[8] = {Point(X0,Y0,Z0), Point(X1,Y0,Z0), Point(X1,Y1,Z0), Point(X0,Y1,Z0), Point(X0+Inset,Y0+Inset,Z1), Point(X1-Inset,Y0+Inset,Z1), Point(X1-Inset,Y1-Inset,Z1), Point(X0+Inset,Y1-Inset,Z1)};
            const int Faces[6][4] = {{0,3,2,1},{4,5,6,7},{0,1,5,4},{3,7,6,2},{0,4,7,3},{1,2,6,5}};
            for (const auto& F : Faces) Face({V[F[0]],V[F[1]],V[F[2]],V[F[3]]}, Material);
        }
        void Cylinder(float X, float Y, float Z0, float Z1, float Radius, EMaterial Material, int Sides = 12, float TopRadius = -1.0f, bool bCaps = true)
        {
            if (Z1 <= Z0 || Radius <= 0.0f) return;
            if (TopRadius < 0.0f) TopRadius = Radius;
            std::vector<int> Bottom, Top;
            const int Apex = TopRadius < 0.001f ? Point(X,Y,Z1) : -1;
            for (int I = 0; I < Sides; ++I)
            {
                const float A = 6.28318530718f * static_cast<float>(I) / static_cast<float>(Sides);
                const float C = std::cos(A), S = std::sin(A);
                Bottom.push_back(Point(X + C * Radius, Y + S * Radius, Z0));
                Top.push_back(Apex >= 0 ? Apex : Point(X + C * TopRadius, Y + S * TopRadius, Z1));
            }
            const int BC = bCaps ? Point(X, Y, Z0) : -1, TC = bCaps && Apex < 0 ? Point(X, Y, Z1) : -1;
            for (int I = 0; I < Sides; ++I)
            {
                const int N = (I + 1) % Sides;
                if (Apex >= 0) Face({Bottom[I],Bottom[N],Apex}, Material, true);
                else Face({Bottom[I],Bottom[N],Top[N],Top[I]}, Material, true);
                if (bCaps) { Face({BC,Bottom[N],Bottom[I]}, Material); if (TC >= 0) Face({TC,Top[I],Top[N]}, Material); }
            }
        }
        void Disc(float X, float Y, float Z, float Radius, EMaterial Material, int Sides = 16, bool bUp = true)
        {
            const int Center = Point(X,Y,Z);
            std::vector<int> Ring;
            for (int I = 0; I < Sides; ++I) { const float A = 6.28318530718f * static_cast<float>(I)/static_cast<float>(Sides); Ring.push_back(Point(X+std::cos(A)*Radius,Y+std::sin(A)*Radius,Z)); }
            for (int I = 0; I < Sides; ++I) { const int N = (I+1)%Sides; if (bUp) Face({Center,Ring[I],Ring[N]},Material); else Face({Center,Ring[N],Ring[I]},Material); }
        }
        void ExtrudeX(const std::vector<FPoint>& Polygon, float X0, float X1, EMaterial Material)
        {
            if (Polygon.size() < 3) return;
            std::vector<FPoint> P = Polygon;
            float Area = 0.0f;
            for (std::size_t I = 0; I < P.size(); ++I) { const std::size_t N = (I+1)%P.size(); Area += P[I].Y*P[N].Z-P[N].Y*P[I].Z; }
            if (Area < 0.0f) std::reverse(P.begin(),P.end());
            std::vector<int> A, B;
            for (const FPoint& V : P) { A.push_back(Point(X0,V.Y,V.Z)); B.push_back(Point(X1,V.Y,V.Z)); }
            for (std::size_t I = 1; I + 1 < P.size(); ++I) { Face({A[0],A[I+1],A[I]}, Material); Face({B[0],B[I],B[I+1]}, Material); }
            for (std::size_t I = 0; I < P.size(); ++I) { const std::size_t N = (I+1)%P.size(); Face({A[I],A[N],B[N],B[I]}, Material); }
        }
        void ExtrudeY(const std::vector<FPoint>& Polygon, float Y0, float Y1, EMaterial Material)
        {
            if (Polygon.size() < 3) return;
            std::vector<FPoint> P = Polygon;
            float Area = 0.0f;
            for (std::size_t I = 0; I < P.size(); ++I) { const std::size_t N = (I+1)%P.size(); Area += P[I].X*P[N].Z-P[N].X*P[I].Z; }
            if (Area < 0.0f) std::reverse(P.begin(),P.end());
            std::vector<int> A, B;
            for (const FPoint& V : P) { A.push_back(Point(V.X,Y0,V.Z)); B.push_back(Point(V.X,Y1,V.Z)); }
            for (std::size_t I = 1; I + 1 < P.size(); ++I) { Face({A[0],A[I],A[I+1]}, Material); Face({B[0],B[I+1],B[I]}, Material); }
            for (std::size_t I = 0; I < P.size(); ++I) { const std::size_t N = (I+1)%P.size(); Face({A[I],B[I],B[N],A[N]}, Material); }
        }
    };

    struct FOpening { float A, B, Low, High; };
    struct FArchOpening { float Center, Width, Base, Rise; };

    inline bool InArch(float Coordinate, float Z, const FArchOpening* Arch)
    {
        if (!Arch || Z <= Arch->Base || Z >= Arch->Base + Arch->Rise) return false;
        const float Distance = std::abs(Coordinate - Arch->Center);
        return Distance < Arch->Width && Z < Arch->Base + Arch->Rise * (1.0f - Distance / Arch->Width);
    }

    inline void ArchCuts(std::vector<float>& Axis, std::vector<float>& Zs, float A0, float A1, float Z0, float Z1, const FArchOpening* Arch)
    {
        if (!Arch) return;
        for (int I = 0; I <= 16; ++I)
        {
            const float A = Arch->Center - Arch->Width + 2.0f * Arch->Width * static_cast<float>(I) / 16.0f;
            const float Z = Arch->Base + Arch->Rise * static_cast<float>(I) / 16.0f;
            if (A > A0 && A < A1) Axis.push_back(A);
            if (Z > Z0 && Z < Z1) Zs.push_back(Z);
        }
    }

    inline void WallPanel(FBuilder& B, float X0, float X1, float Y0, float Y1, float Z0, float Z1, const std::vector<FOpening>& Holes, EMaterial Material, const FArchOpening* Arch = nullptr)
    {
        std::vector<float> Ys{Y0,Y1}, Zs{Z0,Z1};
        for (const FOpening& H : Holes) { Ys.push_back(H.A); Ys.push_back(H.B); Zs.push_back(H.Low); Zs.push_back(H.High); }
        ArchCuts(Ys,Zs,Y0,Y1,Z0,Z1,Arch);
        std::sort(Ys.begin(),Ys.end()); Ys.erase(std::unique(Ys.begin(),Ys.end()),Ys.end());
        std::sort(Zs.begin(),Zs.end()); Zs.erase(std::unique(Zs.begin(),Zs.end()),Zs.end());
        for (std::size_t Z = 0; Z + 1 < Zs.size(); ++Z)
        {
            float Start = Ys.front(); bool bOpen = false;
            for (std::size_t Y = 0; Y + 1 < Ys.size(); ++Y)
            {
                const float YM = (Ys[Y]+Ys[Y+1])*0.5f, ZM = (Zs[Z]+Zs[Z+1])*0.5f;
                bool bHole = false;
                for (const FOpening& H : Holes) if (YM > H.A && YM < H.B && ZM > H.Low && ZM < H.High) { bHole = true; break; }
                bHole = bHole || InArch(YM,ZM,Arch);
                if (!bHole && !bOpen) { Start = Ys[Y]; bOpen = true; }
                if (bHole && bOpen) { B.Box(X0,Start,Zs[Z],X1,Ys[Y],Zs[Z+1],Material); bOpen = false; }
            }
            if (bOpen) B.Box(X0,Start,Zs[Z],X1,Ys.back(),Zs[Z+1],Material);
        }
    }

    inline void WallPanelY(FBuilder& B, float X0, float X1, float Y0, float Y1, float Z0, float Z1, const std::vector<FOpening>& Holes, EMaterial Material, const FArchOpening* Arch = nullptr)
    {
        std::vector<float> Xs{X0,X1}, Zs{Z0,Z1};
        for (const FOpening& H : Holes) { Xs.push_back(H.A); Xs.push_back(H.B); Zs.push_back(H.Low); Zs.push_back(H.High); }
        ArchCuts(Xs,Zs,X0,X1,Z0,Z1,Arch);
        std::sort(Xs.begin(),Xs.end()); Xs.erase(std::unique(Xs.begin(),Xs.end()),Xs.end());
        std::sort(Zs.begin(),Zs.end()); Zs.erase(std::unique(Zs.begin(),Zs.end()),Zs.end());
        for (std::size_t Z = 0; Z + 1 < Zs.size(); ++Z) for (std::size_t X = 0; X + 1 < Xs.size(); ++X)
        {
            const float XM = (Xs[X]+Xs[X+1])*0.5f, ZM = (Zs[Z]+Zs[Z+1])*0.5f;
            bool bHole = false;
            for (const FOpening& H : Holes) if (XM > H.A && XM < H.B && ZM > H.Low && ZM < H.High) { bHole = true; break; }
            bHole = bHole || InArch(XM,ZM,Arch);
            if (!bHole) B.Box(Xs[X],Y0,Zs[Z],Xs[X+1],Y1,Zs[Z+1],Material);
        }
    }

    inline void PlateWithHole(FBuilder& B, float X0, float X1, float Y0, float Y1, float Z0, float Z1, float HX0, float HX1, float HY0, float HY1, EMaterial Material)
    {
        const float Xs[] = {X0,HX0,HX1,X1}, Ys[] = {Y0,HY0,HY1,Y1};
        for (int X = 0; X < 3; ++X) for (int Y = 0; Y < 3; ++Y) if (X != 1 || Y != 1) B.Box(Xs[X],Ys[Y],Z0,Xs[X+1],Ys[Y+1],Z1,Material);
    }

    inline void Arch(FBuilder& B, float X, float Y, float Z, float Width, float Height, EMaterial Material, bool bPointed = false)
    {
        const int Segments = 8;
        for (int I = 0; I < Segments; ++I)
        {
            const float A = 3.14159265359f * static_cast<float>(I) / static_cast<float>(Segments);
            const float C = 3.14159265359f * static_cast<float>(I+1) / static_cast<float>(Segments);
            const float Y0 = Y + std::cos(A) * Width, Y1 = Y + std::cos(C) * Width;
            const float Z0 = Z + (bPointed ? (1.0f - std::abs(std::cos(A))) * Height : std::sin(A) * Height);
            const float Z1 = Z + (bPointed ? (1.0f - std::abs(std::cos(C))) * Height : std::sin(C) * Height);
            const float Inset = 4.0f;
            std::vector<FPoint> P{{0,Y0,Z0},{0,Y1,Z1},{0,Y1 * (1.0f-Inset/Width) + Y * Inset/Width,Z1-Inset},{0,Y0 * (1.0f-Inset/Width) + Y * Inset/Width,Z0-Inset}};
            B.ExtrudeX(P,X-3.0f,X+3.0f,Material);
        }
    }

    inline void Gear(FBuilder& B, float X, float Y, float Z, float Radius)
    {
        const int Sides = 12;
        for (int I = 0; I < Sides; ++I)
        {
            const float A = 6.28318530718f * static_cast<float>(I) / static_cast<float>(Sides);
            const float YY = Y + std::cos(A) * Radius, ZZ = Z + std::sin(A) * Radius;
            B.Box(X-3.0f,YY-2.0f,ZZ-2.0f,X+3.0f,YY+2.0f,ZZ+2.0f,EMaterial::Brass);
        }
        for (int I = 0; I < 8; ++I)
        {
            const float A = 6.28318530718f * static_cast<float>(I) / 8.0f;
            B.Box(X-2.0f,Y+std::cos(A)*Radius*0.45f-1.5f,Z+std::sin(A)*Radius*0.45f-1.5f,X+2.0f,Y+std::cos(A)*Radius*0.45f+1.5f,Z+std::sin(A)*Radius*0.45f+1.5f,EMaterial::Metal);
        }
        B.Box(X-4.0f,Y-4.0f,Z-4.0f,X+4.0f,Y+4.0f,Z+4.0f,EMaterial::Brass);
    }

    inline void Shell(FBuilder& B, int Style)
    {
        const EMaterial Frame = Style == 2 ? EMaterial::Stone : (Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        for (int X = -1; X <= 1; X += 2) for (int Y = -1; Y <= 1; Y += 2)
        {
            const float X0 = X < 0 ? -48.0f : 42.0f, Y0 = Y < 0 ? -48.0f : 42.0f;
            B.Box(X0,Y0,-50,X0+6,Y0+6,50,Frame);
        }
        if (Style == 1) for (int Y = -1; Y <= 1; Y += 2)
        {
            const float Y0 = Y < 0 ? -51.0f : 44.0f;
            B.ExtrudeY({{-50,0,-48},{45,0,43},{45,0,49},{-50,0,-42}},Y0,Y0+7,EMaterial::Wood);
        }
        if (Style == 3) for (int Y = -1; Y <= 1; Y += 2) B.Cylinder(-28,Y < 0 ? -52.0f : 52.0f,-50,50,3.0f,EMaterial::Brass,8);
    }

    inline void SideWall(FBuilder& B, int Style)
    {
        const EMaterial Wall = Style == 2 || Style == 3 ? EMaterial::Stone : EMaterial::Plaster;
        const FArchOpening WindowArch{0,12,23,12};
        WallPanel(B,44,50,-50,50,-50,50,{{-13,13,-10,22}},Wall,Style == 2 ? &WindowArch : nullptr);
        B.Box(50,-50,-50,53,50,-43,EMaterial::Stone);
        B.Box(50,-50,43,53,50,50,Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        B.Box(50,-50,-50,53,-44,50,Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        B.Box(50,44,-50,53,50,50,Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        B.Box(50,-17,-14,53,17,-9,EMaterial::Stone); B.Box(50,-17,22,53,17,26,EMaterial::Stone);
        if (Style == 1)
        {
            for (int Y = -1; Y <= 1; Y += 2) B.ExtrudeX({{0,static_cast<float>(Y)*15,-43},{0,static_cast<float>(Y)*43,-6},{0,static_cast<float>(Y)*43,-1},{0,static_cast<float>(Y)*15,-38}},50,53,EMaterial::Wood);
            B.Box(50,-50,-3,53,-15,2,EMaterial::Wood); B.Box(50,15,-3,53,50,2,EMaterial::Wood);
        }
        else if (Style == 2)
        {
            for (int Z = -35; Z <= 35; Z += 14) { B.Box(50,-48,static_cast<float>(Z),52,-16,static_cast<float>(Z)+2,EMaterial::Stone); B.Box(50,16,static_cast<float>(Z),52,48,static_cast<float>(Z)+2,EMaterial::Stone); }
            Arch(B,53,0,23,16,16,EMaterial::Stone,true);
        }
        else if (Style == 3)
        {
            for (int Z = -35; Z <= 35; Z += 35) { B.Box(50,-50,static_cast<float>(Z)-2,53,-16,static_cast<float>(Z)+2,EMaterial::Metal); B.Box(50,16,static_cast<float>(Z)-2,53,50,static_cast<float>(Z)+2,EMaterial::Metal); }
            B.Box(50,-43,-50,53,-39,50,EMaterial::Brass); B.Box(50,39,-50,53,43,50,EMaterial::Brass);
        }
    }

    inline void Facade(FBuilder& B, int Style, bool bGround)
    {
        const EMaterial Wall = Style == 2 || Style == 3 ? EMaterial::Stone : EMaterial::Plaster;
        std::vector<FOpening> Holes{{-34,-18,-10,22},{18,34,-10,22}};
        Holes.push_back({-16,16,-50,32});
        const FArchOpening DoorArch{0,16,32,bGround ? 11.0f : 8.0f};
        WallPanel(B,44,50,-50,50,-50,50,Holes,Wall,Style == 2 ? &DoorArch : nullptr);
        B.Box(50,-50,-50,53,-16,-43,EMaterial::Stone); B.Box(50,16,-50,53,50,-43,EMaterial::Stone);
        B.Box(50,-50,43,53,50,50,Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        B.Box(50,-50,-50,53,-44,50,Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        B.Box(50,44,-50,53,50,50,Style == 3 ? EMaterial::Metal : EMaterial::Wood);
        for (int Side = -1; Side <= 1; Side += 2)
        {
            const float Y = Side < 0 ? -26.0f : 26.0f;
            B.Box(50,Y-11,-14,53,Y+11,-9,EMaterial::Stone);
            B.Box(50,Y-11,22,53,Y+11,26,EMaterial::Stone);
        }
        if (bGround && Style != 2) B.Box(50,-20,32,53,20,37,EMaterial::Stone);
        if (Style == 2) Arch(B,53,0,32,20.0f,bGround ? 15.0f : 12.0f,EMaterial::Stone,true);
        if (Style == 3 && bGround) { B.Box(50,-21,32,53,-16,48,EMaterial::Brass); B.Box(50,16,32,53,21,48,EMaterial::Brass); Gear(B,53,0,42,8); }
        if (Style == 1)
        {
            B.Box(50,-3,32,53,3,50,EMaterial::Wood);
            B.Box(50,-50,-3,53,-18,2,EMaterial::Wood); B.Box(50,18,-3,53,50,2,EMaterial::Wood);
            for (int Side = -1; Side <= 1; Side += 2)
            {
                B.ExtrudeX({{0,static_cast<float>(Side)*18,-43},{0,static_cast<float>(Side)*43,-6},{0,static_cast<float>(Side)*43,-1},{0,static_cast<float>(Side)*18,-38}},50,53,EMaterial::Wood);
                B.ExtrudeX({{0,static_cast<float>(Side)*18,35},{0,static_cast<float>(Side)*43,4},{0,static_cast<float>(Side)*43,9},{0,static_cast<float>(Side)*18,40}},50,53,EMaterial::Wood);
            }
        }
        else if (Style == 2)
        {
            for (int Z = -38; Z <= 38; Z += 14) { B.Box(50,-48,static_cast<float>(Z),52,-36,static_cast<float>(Z)+2,EMaterial::Stone); B.Box(50,36,static_cast<float>(Z),52,48,static_cast<float>(Z)+2,EMaterial::Stone); }
        }
        else if (Style == 3)
        {
            for (int Z = -35; Z <= 35; Z += 35) { B.Box(50,-50,static_cast<float>(Z)-2,53,-18,static_cast<float>(Z)+2,EMaterial::Metal); B.Box(50,18,static_cast<float>(Z)-2,53,50,static_cast<float>(Z)+2,EMaterial::Metal); }
            B.Box(50,-43,-50,53,-39,50,EMaterial::Brass); B.Box(50,39,-50,53,43,50,EMaterial::Brass);
            Gear(B,53,-38,34,7); Gear(B,53,38,34,7);
        }
    }

    inline void Roof(FBuilder& B, bool bSlate)
    {
        const EMaterial M = bSlate ? EMaterial::Slate : EMaterial::Roof;
        B.Box(-50,-50,-15,50,50,5,EMaterial::Wood);
        for (int Y = 0; Y < 6; ++Y) for (int X = 0; X < 8; ++X)
        {
            const float X0 = -50.0f + static_cast<float>(X)*12.5f + (Y%2 ? 3.0f : 0.0f);
            const float Y0 = -50.0f + static_cast<float>(Y)*16.6667f;
            const float X1 = std::min(50.0f,X0+12.0f), Y1 = std::min(50.0f,Y0+16.0f);
            if (X1 > X0 && Y1 > Y0) B.TaperedBox(X0,Y0,5,X1,Y1,15+static_cast<float>((X+Y)%3)*4,1.0f,M);
        }
    }

    inline void Gable(FBuilder& B)
    {
        B.ExtrudeX({{0,-50,-50},{0,50,-50},{0,32.5f,-15},{0,-32.5f,-15}},-50,50,EMaterial::Plaster);
        B.ExtrudeX({{0,-32.5f,-15},{0,-10,-15},{0,-10,15},{0,-17.5f,15}},-50,50,EMaterial::Plaster);
        B.ExtrudeX({{0,10,-15},{0,32.5f,-15},{0,17.5f,15},{0,10,15}},-50,50,EMaterial::Plaster);
        B.ExtrudeX({{0,-17.5f,15},{0,17.5f,15},{0,0,50}},-50,50,EMaterial::Plaster);
        B.ExtrudeX({{0,-50,-50},{0,0,50},{0,5,50},{0,-45,-50}},44,50,EMaterial::Wood);
        B.ExtrudeX({{0,50,-50},{0,0,50},{0,-5,50},{0,45,-50}},44,50,EMaterial::Wood);
        B.Box(44,-50,-50,50,50,-43,EMaterial::Wood); B.Box(44,-3,-50,50,3,-18,EMaterial::Wood); B.Box(44,-3,18,50,3,38,EMaterial::Wood);
        B.Box(44,-12,-18,50,-8,18,EMaterial::Wood); B.Box(44,8,-18,50,12,18,EMaterial::Wood); B.Box(44,-12,-18,50,12,-14,EMaterial::Wood); B.Box(44,-12,14,50,12,18,EMaterial::Wood);
    }

    inline void Window(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,-40,EMaterial::Wood); B.Box(-50,-50,40,50,50,50,EMaterial::Wood);
        B.Box(-50,-50,-40,50,-40,40,EMaterial::Wood); B.Box(-50,40,-40,50,50,40,EMaterial::Wood);
        B.Box(-15,-39,-39,15,39,39,EMaterial::WarmGlass);
        B.Box(15,-4,-39,50,4,39,EMaterial::Brass); B.Box(15,-39,-4,50,39,4,EMaterial::Brass);
        B.Box(42,-46,-50,50,46,-42,EMaterial::Stone);
    }

    inline void Door(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,50,EMaterial::Wood);
        for (int Y = -40; Y <= 40; Y += 20) B.Box(46,static_cast<float>(Y)-1,-48,50,static_cast<float>(Y)+1,48,EMaterial::Wood);
        B.Box(45,-48,-30,50,48,-22,EMaterial::Metal); B.Box(45,-48,22,50,48,30,EMaterial::Metal);
        B.Box(46,24,-5,50,34,5,EMaterial::Brass); B.Box(48,28,-2,52,32,2,EMaterial::Metal);
    }

    inline void Floor(FBuilder& B, bool bOpen)
    {
        if (bOpen) PlateWithHole(B,-50,50,-50,50,-50,50,-39,-4,-42,-8,EMaterial::Wood);
        else B.Box(-50,-50,-50,50,50,50,EMaterial::Wood);
        for (int Y = -45; Y <= 45; Y += 15)
        {
            const float Y0 = static_cast<float>(Y)-1, Y1 = static_cast<float>(Y)+1;
            if (bOpen && Y1 > -42 && Y0 < -8) { B.Box(-50,Y0,46,-39,Y1,51,EMaterial::Wood); B.Box(-4,Y0,46,50,Y1,51,EMaterial::Wood); }
            else B.Box(-50,Y0,46,50,Y1,51,EMaterial::Wood);
        }
        if (bOpen) { B.Box(-40,-43,40,-3,-40,50,EMaterial::Brass); B.Box(-40,-10,40,-3,-7,50,EMaterial::Brass); }
    }

    inline void Foundation(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,-35,EMaterial::Stone);
        B.Box(-46,-46,-35,46,46,42,EMaterial::Wood);
        for (int Y = -45; Y <= 45; Y += 15) B.Box(-46,static_cast<float>(Y)-1,42,46,static_cast<float>(Y)+1,46,EMaterial::Wood);
    }

    inline void Stair(FBuilder& B)
    {
        for (int I = 0; I < 10; ++I)
        {
            const float X = -50.0f + static_cast<float>(I)*10.0f, Z = -50.0f + static_cast<float>(I+1)*10.0f;
            B.Box(X,-48,-50,X+10,48,Z,EMaterial::Wood);
            B.Box(X,-48,Z-2,X+10,48,Z,EMaterial::Stone);
        }
        for (int X = -45; X <= 45; X += 45) for (int Y = -48; Y <= 48; Y += 96)
        {
            const float Z = -45.0f + (static_cast<float>(X)+45.0f);
            B.Box(static_cast<float>(X)-2,static_cast<float>(Y)-2,-48,static_cast<float>(X)+2,static_cast<float>(Y)+2,Z+18,EMaterial::Wood);
        }
    }

    inline void Partition(FBuilder& B)
    {
        WallPanel(B,-50,50,-50,50,-50,50,{{-28,28,-50,40}},EMaterial::Plaster);
        B.Box(-53,-32,-50,53,-27,42,EMaterial::Wood); B.Box(-53,27,-50,53,32,42,EMaterial::Wood); B.Box(-53,-32,38,53,32,43,EMaterial::Wood);
    }

    inline void Table(FBuilder& B)
    {
        B.Box(-50,-50,35,50,50,50,EMaterial::Wood);
        for (int X = -40; X <= 40; X += 80) for (int Y = -40; Y <= 40; Y += 80) B.Box(static_cast<float>(X)-5,static_cast<float>(Y)-5,-50,static_cast<float>(X)+5,static_cast<float>(Y)+5,35,EMaterial::Wood);
        B.Box(-35,-35,28,35,35,34,EMaterial::Wood); B.Cylinder(15,0,50,56,10,EMaterial::Brass,12); B.Cylinder(-20,20,50,53,8,EMaterial::Stone,12);
    }

    inline void Chair(FBuilder& B)
    {
        B.Box(-38,-38,-8,38,38,8,EMaterial::Wood);
        for (int X = -30; X <= 30; X += 60) for (int Y = -30; Y <= 30; Y += 60) B.Box(static_cast<float>(X)-4,static_cast<float>(Y)-4,-50,static_cast<float>(X)+4,static_cast<float>(Y)+4,-8,EMaterial::Wood);
        B.Box(-38,-38,8,-30,38,50,EMaterial::Wood); B.Box(-38,-30,24,-30,30,34,EMaterial::Wood); B.Box(-38,-30,40,-30,30,48,EMaterial::Wood);
    }

    inline void Bed(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,-25,EMaterial::Wood); B.Box(-46,-46,-25,46,46,5,EMaterial::Plaster);
        B.Box(-46,-46,5,46,46,18,EMaterial::Fabric); B.Box(-40,-35,18,-5,35,30,EMaterial::Plaster);
        B.Box(-50,-50,-20,-43,50,50,EMaterial::Wood); B.Box(-43,-45,35,43,45,42,EMaterial::Wood);
    }

    inline void Hearth(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,-42,EMaterial::Stone); B.Box(-50,-50,-42,-42,50,50,EMaterial::Stone);
        B.Box(-42,-50,-42,50,-35,35,EMaterial::Stone); B.Box(-42,35,-42,50,50,35,EMaterial::Stone);
        B.Box(-42,-50,35,50,50,50,EMaterial::Stone); B.Box(-40,-32,-40,15,32,-35,EMaterial::Metal);
        B.Box(-25,-20,-35,5,20,-28,EMaterial::WarmGlass); B.Box(-15,-28,-28,8,-18,-18,EMaterial::Wood); B.Box(-15,18,-28,8,28,-18,EMaterial::Wood);
    }

    inline void Chimney(FBuilder& B)
    {
        B.Box(-45,-45,-50,45,45,35,EMaterial::Stone);
        for (int Z = -40; Z <= 30; Z += 14) { B.Box(-46,-46,static_cast<float>(Z)-1,46,46,static_cast<float>(Z)+1,EMaterial::Stone); }
        PlateWithHole(B,-50,50,-50,50,35,50,-25,25,-25,25,EMaterial::Stone);
        B.Box(-25,-25,50,25,-20,55,EMaterial::Metal); B.Box(-25,20,50,25,25,55,EMaterial::Metal);
        B.Box(-25,-20,50,-20,20,55,EMaterial::Metal); B.Box(20,-20,50,25,20,55,EMaterial::Metal);
    }

    inline void Sign(FBuilder& B)
    {
        B.Box(-50,-8,-8,50,8,8,EMaterial::Metal); B.Box(10,-35,-50,30,35,30,EMaterial::Wood);
        B.Box(30,-28,-43,34,28,23,EMaterial::Fabric); B.Box(34,-20,-30,38,20,10,EMaterial::Brass);
        B.Box(38,-4,-26,42,4,6,EMaterial::Wood);
    }

    inline void Awning(FBuilder& B)
    {
        B.ExtrudeY({{-50,0,40},{50,0,25},{50,0,35},{-50,0,50}},-50,50,EMaterial::Fabric);
        for (int Y = -45; Y <= 45; Y += 18) B.ExtrudeY({{-50,0,38},{50,0,23},{50,0,29},{-50,0,44}},static_cast<float>(Y)-2,static_cast<float>(Y)+2,EMaterial::Wood);
        for (int Y = -40; Y <= 40; Y += 80) { B.Box(-50,static_cast<float>(Y)-2,-50,-44,static_cast<float>(Y)+2,40,EMaterial::Metal); B.Box(44,static_cast<float>(Y)-2,-50,50,static_cast<float>(Y)+2,30,EMaterial::Metal); }
    }

    inline void Balcony(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,-30,EMaterial::Stone);
        for (int Y = -45; Y <= 45; Y += 18) B.Box(-47,static_cast<float>(Y)-3,-30,47,static_cast<float>(Y)+3,-25,EMaterial::Wood);
        B.Box(44,-50,-25,50,50,-18,EMaterial::Metal); B.Box(44,-50,42,50,50,50,EMaterial::Brass);
        for (int Y = -42; Y <= 42; Y += 14) B.Box(44,static_cast<float>(Y)-2,-25,50,static_cast<float>(Y)+2,42,EMaterial::Metal);
        for (int Y = -47; Y <= 47; Y += 94) { B.Box(-50,static_cast<float>(Y)-3,-25,50,static_cast<float>(Y)+3,-18,EMaterial::Metal); B.Box(-50,static_cast<float>(Y)-3,42,50,static_cast<float>(Y)+3,50,EMaterial::Brass); }
        for (int X = -42; X <= 42; X += 42) for (int Y = -47; Y <= 47; Y += 94) B.Box(static_cast<float>(X)-2,static_cast<float>(Y)-3,-25,static_cast<float>(X)+2,static_cast<float>(Y)+3,42,EMaterial::Metal);
        B.Box(-50,-45,-50,-35,-30,-25,EMaterial::Wood); B.Box(-50,30,-50,-35,45,-25,EMaterial::Wood);
    }

    inline void Lantern(FBuilder& B)
    {
        B.Cylinder(0,0,-50,20,7,EMaterial::Metal,12); B.Box(-12,-12,-50,12,12,-42,EMaterial::Stone);
        B.Box(-8,-6,18,35,6,25,EMaterial::Metal); B.Box(28,-12,25,42,12,42,EMaterial::WarmGlass);
        for (int Y = -12; Y <= 12; Y += 24) B.Box(27,static_cast<float>(Y)-2,23,43,static_cast<float>(Y)+2,44,EMaterial::Metal);
        B.Box(26,-15,42,44,15,48,EMaterial::Metal); B.Cylinder(35,0,48,52,12,EMaterial::Metal,8,0.0f);
    }

    inline void Bench(FBuilder& B)
    {
        for (int Y = -40; Y <= 40; Y += 20) B.Box(-45,static_cast<float>(Y)-6,-5,45,static_cast<float>(Y)+6,5,EMaterial::Wood);
        for (int X = -35; X <= 35; X += 70) { B.Box(static_cast<float>(X)-4,-35,-50,static_cast<float>(X)+4,35,-5,EMaterial::Metal); B.Box(static_cast<float>(X)-4,-35,5,static_cast<float>(X)+4,-28,45,EMaterial::Metal); }
        B.Box(-45,-38,22,45,-30,32,EMaterial::Wood); B.Box(-45,-38,38,45,-30,48,EMaterial::Wood);
    }

    inline void Banner(FBuilder& B)
    {
        B.Cylinder(0,0,-50,50,4,EMaterial::Wood,10); B.Box(-6,-45,35,6,45,42,EMaterial::Metal);
        B.Box(-3,-35,-45,3,35,35,EMaterial::Fabric); B.Box(3,-12,-30,7,12,20,EMaterial::Brass);
    }

    inline void Paving(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,-15,EMaterial::Road);
        for (int Y = 0; Y < 6; ++Y) for (int X = 0; X < 6; ++X)
        {
            const float X0 = -49.0f + static_cast<float>(X)*16.5f + (Y%2 ? 4.0f : 0.0f);
            const float Y0 = -49.0f + static_cast<float>(Y)*16.5f;
            const float X1 = std::min(49.0f,X0+15.0f), Y1 = std::min(49.0f,Y0+15.0f);
            if (X1>X0 && Y1>Y0) B.TaperedBox(X0,Y0,-15,X1,Y1,40+static_cast<float>((X+Y*2)%3)*5,1.2f,(X+Y)%4==0 ? EMaterial::Stone : EMaterial::Road);
        }
    }

    inline void Plaza(FBuilder& B)
    {
        B.Cylinder(0,0,-50,-38,50,EMaterial::Road,32);
        for (int Ring = 0; Ring < 4; ++Ring) for (int I = 0; I < 20; ++I)
        {
            const float A = 6.28318530718f * (static_cast<float>(I)+(Ring%2 ? 0.5f : 0.0f))/20.0f;
            const float C = A + 6.28318530718f/20.0f*0.88f;
            const float R0 = 3.0f + static_cast<float>(Ring)*11.5f, R1 = R0+10.0f;
            const FPoint P0{R0*std::cos(A),R0*std::sin(A),-38}, P1{R1*std::cos(A),R1*std::sin(A),-38}, P2{R1*std::cos(C),R1*std::sin(C),-38}, P3{R0*std::cos(C),R0*std::sin(C),-38};
            B.Quad(P0,P3,P2,P1,(I+Ring)%3==0 ? EMaterial::Stone : EMaterial::Road);
            B.Quad({P0.X,P0.Y,50},{P1.X,P1.Y,50},{P2.X,P2.Y,50},{P3.X,P3.Y,50},(I+Ring)%3==0 ? EMaterial::Stone : EMaterial::Road);
            B.Quad(P0,P1,{P1.X,P1.Y,50},{P0.X,P0.Y,50},EMaterial::Road); B.Quad(P1,P2,{P2.X,P2.Y,50},{P1.X,P1.Y,50},EMaterial::Road);
            B.Quad(P2,P3,{P3.X,P3.Y,50},{P2.X,P2.Y,50},EMaterial::Road); B.Quad(P3,P0,{P0.X,P0.Y,50},{P3.X,P3.Y,50},EMaterial::Road);
        }
    }

    inline void Market(FBuilder& B)
    {
        for (int X = -42; X <= 42; X += 84) for (int Y = -42; Y <= 42; Y += 84) B.Box(static_cast<float>(X)-4,static_cast<float>(Y)-4,-50,static_cast<float>(X)+4,static_cast<float>(Y)+4,35,EMaterial::Wood);
        B.Box(-48,-48,-15,48,48,0,EMaterial::Wood); B.Box(-50,-50,-2,50,50,5,EMaterial::Stone);
        for (int Y = -48; Y <= 48; Y += 16) B.Box(-50,static_cast<float>(Y)-2,35,50,static_cast<float>(Y)+2,42,EMaterial::Wood);
        B.ExtrudeY({{-50,0,38},{0,0,50},{0,0,44},{-50,0,32}},-50,50,EMaterial::Fabric);
        B.ExtrudeY({{0,0,50},{50,0,38},{50,0,32},{0,0,44}},-50,50,EMaterial::Fabric);
        B.Box(-30,-30,5,5,0,22,EMaterial::Wood); B.Box(10,5,5,35,30,20,EMaterial::Roof);
    }

    inline void Crate(FBuilder& B)
    {
        B.Box(-50,-50,-50,50,50,50,EMaterial::Wood);
        for (int Z = -35; Z <= 35; Z += 23) { B.Box(-51,-51,static_cast<float>(Z)-2,51,51,static_cast<float>(Z)+2,EMaterial::Wood); }
        B.Box(-51,-51,-50,-43,51,50,EMaterial::Metal); B.Box(43,-51,-50,51,51,50,EMaterial::Metal);
        B.ExtrudeY({{-42,0,-42},{42,0,42},{35,0,42},{-49,0,-35}},-51,51,EMaterial::Wood);
    }

    inline void Barrel(FBuilder& B)
    {
        const float Z[] = {-50,-30,0,30,50}, R[] = {36,45,50,45,36};
        for (int I = 0; I < 4; ++I) B.Cylinder(0,0,Z[I],Z[I+1],R[I],EMaterial::Wood,16,R[I+1],false);
        for (int ZH : {-30,0,30}) B.Cylinder(0,0,static_cast<float>(ZH)-3,static_cast<float>(ZH)+3,ZH == 0 ? 52.0f : 48.0f,EMaterial::Metal,16,-1.0f,false);
        B.Disc(0,0,50,36,EMaterial::Wood,16,true); B.Disc(0,0,-50,36,EMaterial::Wood,16,false);
    }

    inline void Gate(FBuilder& B)
    {
        const FArchOpening Passage{0,20.5f,18,23};
        WallPanelY(B,-50,50,-50,50,-50,50,{{-22,22,-50,18}},EMaterial::Stone,&Passage);
        const int Segments = 8;
        for (int I = 0; I < Segments; ++I)
        {
            const float A = 3.14159265359f * static_cast<float>(I) / static_cast<float>(Segments), C = 3.14159265359f * static_cast<float>(I+1) / static_cast<float>(Segments);
            const float X0 = std::cos(A)*25, X1 = std::cos(C)*25, Z0 = 18+(1.0f-std::abs(std::cos(A)))*27, Z1 = 18+(1.0f-std::abs(std::cos(C)))*27;
            B.ExtrudeY({{X0,0,Z0},{X1,0,Z1},{X1*0.82f,0,Z1-4},{X0*0.82f,0,Z0-4}},-53,53,EMaterial::Stone);
        }
        for (int X = -45; X <= 45; X += 90) B.Box(static_cast<float>(X)-5,-53,-50,static_cast<float>(X)+5,53,50,EMaterial::Stone);
        B.Box(-50,-53,42,50,53,50,EMaterial::Stone);
    }

    inline void TowerWall(FBuilder& B)
    {
        WallPanel(B,44,50,-50,50,-50,50,{{-18,18,-50,-20},{-8,8,20,38}},EMaterial::Stone);
        WallPanel(B,-50,-44,-50,50,-50,50,{{-8,8,20,38}},EMaterial::Stone);
        B.Box(-50,-50,-50,50,-44,50,EMaterial::Stone); B.Box(-50,44,-50,50,50,50,EMaterial::Stone);
        B.Box(-44,-44,-50,44,44,-48,EMaterial::Stone);
        for (int Y = -45; Y <= 45; Y += 30) B.Box(-50,static_cast<float>(Y)-5,40,50,static_cast<float>(Y)+5,50,EMaterial::Stone);
        for (int X = -45; X <= 45; X += 30) B.Box(static_cast<float>(X)-5,-50,40,static_cast<float>(X)+5,50,50,EMaterial::Stone);
    }

    inline void TowerRoof(FBuilder& B)
    {
        B.Cylinder(0,0,-50,50,50,EMaterial::Slate,16,0.0f);
        for (int I = 0; I < 12; ++I)
        {
            const float A = 6.28318530718f * static_cast<float>(I)/12.0f;
            B.Box(std::cos(A)*45-2,std::sin(A)*45-2,-48,std::cos(A)*45+2,std::sin(A)*45+2,-35,EMaterial::Metal);
        }
    }

    inline void Civic(FBuilder& B, bool bChapel)
    {
        B.Box(-50,-50,-50,-44,50,50,EMaterial::Stone); B.Box(-50,-50,-50,50,-44,50,EMaterial::Stone); B.Box(-50,44,-50,50,50,50,EMaterial::Stone);
        const FArchOpening DoorArch{0,25,20,20};
        WallPanel(B,44,50,-50,50,-50,50,{{-26,26,-50,20},{-42,-30,-5,28},{30,42,-5,28}},EMaterial::Stone,&DoorArch);
        Arch(B,53,0,20,29,24,EMaterial::Stone,true);
        for (int Y = -42; Y <= 42; Y += 84) B.Box(42,static_cast<float>(Y)-5,-50,53,static_cast<float>(Y)+5,50,EMaterial::Stone);
        if (!bChapel) { B.Box(-50,-50,42,50,50,50,EMaterial::Slate); B.Box(-45,-45,35,45,45,42,EMaterial::Wood); }
    }

    inline void Industrial(FBuilder& B)
    {
        B.Box(-50,-50,-50,-44,50,50,EMaterial::Metal); B.Box(-50,-50,-50,50,-44,50,EMaterial::Stone); B.Box(-50,44,-50,50,50,50,EMaterial::Stone);
        WallPanel(B,44,50,-50,50,-50,50,{{-25,25,-50,25},{-42,-32,5,35},{32,42,5,35}},EMaterial::Metal);
        B.Box(50,-29,25,53,29,31,EMaterial::Brass); B.Box(50,-50,43,53,50,50,EMaterial::Brass);
        for (int Y = -42; Y <= 42; Y += 84) B.Box(50,static_cast<float>(Y)-4,-50,53,static_cast<float>(Y)+4,50,EMaterial::Brass);
        B.Box(-50,-50,42,50,50,50,EMaterial::Slate); Gear(B,53,0,39,8);
    }

    inline FMesh Build(EMesh Mesh);

    struct FBounds { FPoint Min, Max; };

    inline FBounds Bounds(EMesh Mesh)
    {
        static const std::array<FBounds, static_cast<std::size_t>(EMesh::Count)> Values = []
        {
            std::array<FBounds, static_cast<std::size_t>(EMesh::Count)> Result{};
            for (int Index = 0; Index < static_cast<int>(EMesh::Count); ++Index)
            {
                const FMesh Data = Build(static_cast<EMesh>(Index));
                FPoint Min{1e9f,1e9f,1e9f}, Max{-1e9f,-1e9f,-1e9f};
                for (const FPoint& P : Data.Vertices) { Min.X = std::min(Min.X,P.X); Min.Y = std::min(Min.Y,P.Y); Min.Z = std::min(Min.Z,P.Z); Max.X = std::max(Max.X,P.X); Max.Y = std::max(Max.Y,P.Y); Max.Z = std::max(Max.Z,P.Z); }
                if (Data.Vertices.empty()) { Min = {-50,-50,-50}; Max = {50,50,50}; }
                Result[static_cast<std::size_t>(Index)] = {Min,Max};
            }
            return Result;
        }();
        return Mesh < EMesh::Count ? Values[static_cast<std::size_t>(Mesh)] : FBounds{{-50,-50,-50},{50,50,50}};
    }

    inline FMesh Build(EMesh Mesh)
    {
        FBuilder B;
        switch (Mesh)
        {
            case EMesh::ShellMedieval: Shell(B,0); break; case EMesh::ShellTimber: Shell(B,1); break; case EMesh::ShellGothic: Shell(B,2); break; case EMesh::ShellSteampunk: Shell(B,3); break;
            case EMesh::SideMedieval: SideWall(B,0); break; case EMesh::SideTimber: SideWall(B,1); break; case EMesh::SideGothic: SideWall(B,2); break; case EMesh::SideSteampunk: SideWall(B,3); break;
            case EMesh::FacadeMedievalGround: Facade(B,0,true); break; case EMesh::FacadeMedievalUpper: Facade(B,0,false); break;
            case EMesh::FacadeTimberGround: Facade(B,1,true); break; case EMesh::FacadeTimberUpper: Facade(B,1,false); break;
            case EMesh::FacadeGothicGround: Facade(B,2,true); break; case EMesh::FacadeGothicUpper: Facade(B,2,false); break;
            case EMesh::FacadeSteampunkGround: Facade(B,3,true); break; case EMesh::FacadeSteampunkUpper: Facade(B,3,false); break;
            case EMesh::RoofTile: Roof(B,false); break; case EMesh::RoofSlate: Roof(B,true); break; case EMesh::Gable: Gable(B); break;
            case EMesh::Window: Window(B); break; case EMesh::Door: Door(B); break; case EMesh::Foundation: Foundation(B); break; case EMesh::Ceiling: Floor(B,false); break; case EMesh::Floor: Floor(B,true); break;
            case EMesh::Stair: Stair(B); break; case EMesh::Partition: Partition(B); break; case EMesh::Table: Table(B); break; case EMesh::Chair: Chair(B); break; case EMesh::Bed: Bed(B); break;
            case EMesh::Hearth: Hearth(B); break; case EMesh::Chimney: Chimney(B); break; case EMesh::Sign: Sign(B); break; case EMesh::Awning: Awning(B); break; case EMesh::Balcony: Balcony(B); break;
            case EMesh::Lantern: Lantern(B); break; case EMesh::Bench: Bench(B); break; case EMesh::Banner: Banner(B); break; case EMesh::Paving: Paving(B); break; case EMesh::Plaza: Plaza(B); break;
            case EMesh::Market: Market(B); break; case EMesh::Crate: Crate(B); break; case EMesh::Barrel: Barrel(B); break; case EMesh::Gate: Gate(B); break;
            case EMesh::TowerWall: TowerWall(B); break; case EMesh::TowerWhole: TowerWall(B); B.Cylinder(0,0,20,50,52,EMaterial::Slate,16,0.0f); break;
            case EMesh::TowerRoof: TowerRoof(B); break; case EMesh::Chapel: Civic(B,true); break; case EMesh::Civic: Civic(B,false); break; case EMesh::Industrial: Industrial(B); break; default: break;
        }
        return B.Mesh;
    }
}
