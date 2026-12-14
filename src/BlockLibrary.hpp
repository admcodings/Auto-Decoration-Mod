#pragma once

#include "Presets.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace adm {

    namespace Obj {
        inline constexpr int SolidBlock = 211;
        inline constexpr int BevelBlock = 915;
        inline constexpr int LineBeam   = 1753;
        inline constexpr int RimLine    = 503;
        inline constexpr int GlowOrb    = 1764;
        inline constexpr int CloudPuff  = 1888;
        inline constexpr int StarCross  = 1700;
        inline constexpr int HalfSlab   = 658;
        inline constexpr int Slope45    = 710;
        inline constexpr int SlopeHigh  = 714;
    }

    inline constexpr int LB4 = -3;
    inline constexpr int LB3 = -1;
    inline constexpr int LB2 = 1;
    inline constexpr int LB1 = 3;
    inline constexpr int LT1 = 5;

    enum class Category : uint8_t {
        Solid, Bevel, Panel, Cluster, Overhang, Hanging, Core, Fractured
    };

    enum class Exposure : uint8_t {
        Any,
        Top,
        Bottom,
        Side
    };

    enum PartFlag : uint8_t {
        FlagNone = 0,
        FlagFlipX = 1 << 0,
        FlagFlipY = 1 << 1
    };

    struct Part {
        int objectId;
        float x, y;
        float rotation;
        float scaleX, scaleY;
        int zOrder;
        int zLayer;
        Slot color;
        Slot detail;
        uint8_t flags;
    };

    struct BlockDesign {
        const char* name;
        Category category;
        Exposure exposure;
        std::vector<Part> parts;
    };

    namespace lib {

        using enum Slot;
        using enum Category;
        using enum Exposure;

        constexpr int SB = Obj::SolidBlock;
        constexpr int BV = Obj::BevelBlock;
        constexpr int LN = Obj::LineBeam;
        constexpr int RM = Obj::RimLine;
        constexpr int GL = Obj::GlowOrb;
        constexpr int CL = Obj::CloudPuff;
        constexpr int ST = Obj::StarCross;

        constexpr Part P(int id, float x, float y, float rot, float sx, float sy,
                         int z, Slot color, int layer = LB2,
                         uint8_t flags = FlagNone, Slot detail = Slot::Count) {
            return Part{id, x, y, rot, sx, sy, z, layer, color, detail, flags};
        }

        constexpr Part Halo(float s = 1.32f) { return P(GL, 0.f, 0.f, 0.f, s, s, -8, Glow, LB4); }
        constexpr Part Outl(float s = 1.00f) { return P(SB, 0.f, 0.f, 0.f, s, s, -3, Outline, LB3); }
        constexpr Part Fil(float s = 0.90f, Slot c = Fill) { return P(SB, 0.f, 0.f, 0.f, s, s, -2, c, LB2); }
        constexpr Part Bas(float s = 1.00f)  { return P(SB, 0.f, 0.f, 0.f, s, s, -3, Base, LB3); }

        inline const std::vector<BlockDesign>& snowGlacial() {
            static const std::vector<BlockDesign> v = {
                {"3D Layered Snowdrift", Overhang, Top, {
                    Halo(1.35f), Bas(1.00f), Fil(0.90f),
                    P(BV, 0.f, -0.05f, 0.f, 0.84f, 0.78f, 0, Detail, LB2),
                    P(GL, 0.f, 0.20f, 0.f, 0.85f, 0.55f, 2, Accent1, LB1),
                    P(CL, -0.18f, 0.43f, 0.f, 0.58f, 0.32f, 4, Accent2, LB1),
                    P(CL, 0.18f, 0.44f, 0.f, 0.56f, 0.30f, 5, Highlight, LB1)
                }},
                {"Translucent Glacier Shelf", Overhang, Top, {
                    Halo(1.35f), Bas(1.00f), Fil(0.92f, Base),
                    P(BV, 0.f, 0.f, 0.f, 0.80f, 0.80f, 0, Fill, LB2),
                    P(LN, -0.06f, 0.04f, -36.f, 0.90f, 0.18f, 1, Detail, LB2),
                    P(GL, 0.f, 0.35f, 0.f, 0.95f, 0.45f, 3, Glow, LB1),
                    P(RM, 0.f, 0.44f, 0.f, 1.00f, 0.16f, 4, Accent2, LB1),
                    P(ST, -0.24f, 0.36f, 0.f, 0.22f, 0.22f, 5, Highlight, LB1)
                }},
                {"Frosted Alpine Crest", Overhang, Top, {
                    Halo(1.35f), Outl(1.00f), Fil(0.90f),
                    P(BV, 0.f, 0.f, 0.f, 0.82f, 0.82f, 0, Base, LB2),
                    P(CL, -0.22f, 0.40f, 0.f, 0.52f, 0.26f, 3, Accent2, LB1),
                    P(CL, 0.22f, 0.40f, 0.f, 0.52f, 0.26f, 3, Accent2, LB1),
                    P(RM, 0.f, 0.46f, 0.f, 1.00f, 0.14f, 5, Highlight, LB1)
                }},
                {"Snowy Crystal Ridge", Overhang, Top, {
                    Halo(1.35f), Bas(1.00f), Fil(0.90f),
                    P(LN, -0.20f, 0.52f, 75.f, 0.44f, 0.14f, 2, Accent1, LB1),
                    P(LN, 0.20f, 0.52f, 105.f, 0.44f, 0.14f, 2, Detail, LB1),
                    P(CL, 0.f, 0.42f, 0.f, 0.86f, 0.26f, 4, Accent2, LB1),
                    P(GL, 0.f, 0.42f, 0.f, 0.80f, 0.45f, 3, Glow, LB1)
                }},
                {"Tapered Icicle Trio", Hanging, Bottom, {
                    Halo(1.30f), Bas(1.00f), Fil(0.90f),
                    P(BV, 0.f, 0.f, 0.f, 0.80f, 0.80f, 0, Detail, LB2),
                    P(LN, -0.26f, -0.58f, 90.f, 0.46f, 0.14f, 3, Detail, LB1),
                    P(LN, 0.02f, -0.66f, 90.f, 0.62f, 0.18f, 4, Accent1, LB1),
                    P(LN, 0.26f, -0.56f, 90.f, 0.42f, 0.13f, 3, Highlight, LB1),
                    P(GL, 0.f, -0.55f, 0.f, 0.85f, 0.55f, 2, Glow, LB1)
                }},
                {"Glacier Ceiling Frost", Hanging, Bottom, {
                    Halo(1.30f), Bas(1.00f), Fil(0.90f),
                    P(CL, 0.f, -0.40f, 0.f, 0.82f, 0.22f, 2, Accent2, LB1),
                    P(LN, -0.16f, -0.60f, 90.f, 0.54f, 0.16f, 3, Accent1, LB1),
                    P(LN, 0.18f, -0.56f, 90.f, 0.46f, 0.14f, 4, Highlight, LB1)
                }},
                {"Glacial Glass Reflection", Fractured, Any, {
                    Halo(1.30f), Bas(1.00f), Fil(0.92f, Base),
                    P(BV, 0.f, 0.f, 0.f, 0.82f, 0.82f, 0, Fill, LB2),
                    P(LN, -0.09f, 0.07f, 42.f, 0.92f, 0.20f, 1, Detail, LB2),
                    P(LN, 0.08f, -0.06f, 42.f, 0.90f, 0.06f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.72f, 0.72f, 3, Glow, LB1)
                }},
                {"Deep Glacier Fracture", Fractured, Any, {
                    Halo(1.30f), Outl(1.00f), Fil(0.90f),
                    P(BV, 0.f, 0.f, 0.f, 0.84f, 0.84f, 0, Base, LB2),
                    P(LN, -0.06f, 0.08f, 34.f, 0.80f, 0.06f, 2, Shadow, LB1),
                    P(LN, -0.05f, 0.07f, 34.f, 0.78f, 0.03f, 3, Accent1, LB1),
                    P(LN, 0.12f, -0.12f, -28.f, 0.54f, 0.04f, 3, Highlight, LB1)
                }},
                {"Permafrost Layered Ice", Bevel, Any, {
                    Halo(1.30f), Bas(1.00f), Fil(0.90f, Shadow),
                    P(BV, 0.f, 0.f, 0.f, 0.86f, 0.86f, 0, Base, LB2),
                    P(BV, 0.f, 0.f, 0.f, 0.64f, 0.64f, 1, Detail, LB2),
                    P(LN, 0.f, 0.f, -42.f, 0.86f, 0.07f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.65f, 0.65f, 3, Glow, LB1)
                }},
                {"Arctic Snowflake Core", Core, Any, {
                    Halo(1.35f), Outl(1.00f), Fil(0.90f),
                    P(BV, 0.f, 0.f, 45.f, 0.54f, 0.54f, 1, Detail, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.70f, 0.70f, 2, Accent1, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.44f, 0.44f, 3, Highlight, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.30f, 0.30f, 4, Accent2, LB1)
                }},
                {"Frozen Tundra Slate", Panel, Any, {
                    Halo(1.30f), Bas(1.00f), Fil(0.92f),
                    P(SB, 0.f, 0.19f, 0.f, 0.88f, 0.42f, 0, Detail, LB2),
                    P(SB, 0.f, -0.20f, 0.f, 0.88f, 0.38f, 0, Base, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.90f, 0.06f, 2, Highlight, LB1)
                }},
                {"Glacier Diamond Prism", Core, Any, {
                    Halo(1.35f), Outl(1.00f), Fil(0.90f),
                    P(BV, 0.f, 0.f, 45.f, 0.62f, 0.62f, 0, Base, LB2),
                    P(BV, 0.f, 0.f, 45.f, 0.38f, 0.38f, 1, Accent1, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.60f, 0.60f, 2, Highlight, LB1)
                }},
                {"Subzero Dual Split", Panel, Any, {
                    Halo(1.30f), Outl(1.00f),
                    P(SB, -0.21f, 0.f, 0.f, 0.40f, 0.88f, -2, Fill, LB2),
                    P(SB, 0.21f, 0.f, 0.f, 0.40f, 0.88f, -2, Detail, LB2),
                    P(LN, 0.f, 0.f, 90.f, 0.88f, 0.07f, 1, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.60f, 0.60f, 2, Glow, LB1)
                }},
                {"Cryo Lattice Tile", Panel, Any, {
                    Halo(1.30f), Bas(1.00f), Fil(0.90f),
                    P(LN, -0.22f, 0.f, 90.f, 0.86f, 0.06f, 1, Detail, LB2),
                    P(LN, 0.22f, 0.f, 90.f, 0.86f, 0.06f, 1, Detail, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.86f, 0.07f, 2, Accent1, LB1)
                }},
                {"Iceberg Corner Cut", Bevel, Any, {
                    Halo(1.30f), Outl(1.00f), Fil(0.90f),
                    P(BV, -0.12f, 0.12f, 15.f, 0.60f, 0.60f, 0, Detail, LB2),
                    P(BV, 0.12f, -0.12f, -15.f, 0.60f, 0.60f, 0, Base, LB2),
                    P(ST, 0.f, 0.f, 0.f, 0.26f, 0.26f, 2, Highlight, LB1)
                }},
                {"Aurora Ice Block", Solid, Any, {
                    Halo(1.38f), Outl(1.00f), Fil(0.90f),
                    P(GL, -0.14f, 0.12f, 0.f, 0.65f, 0.65f, 1, Accent1, LB1),
                    P(GL, 0.14f, -0.12f, 0.f, 0.65f, 0.65f, 1, Detail, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.28f, 0.28f, 2, Highlight, LB1)
                }},
            };
            return v;
        }
           inline const std::vector<BlockDesign>& artemis13() {
            static const std::vector<BlockDesign> v = {
                {"Artemis Gloss Core", Solid, Any, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(BV, 0.f, 0.f, 0.f, 0.82f, 0.82f, 0, Detail, LB2),
                    P(LN, 0.f, 0.18f, 0.f, 0.84f, 0.16f, 1, Highlight, LB1),
                    P(LN, 0.f, -0.34f, 0.f, 0.84f, 0.09f, 2, Accent1, LB1)
                }},
                {"Artemis Rim Plate", Bevel, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(LN, 0.f, 0.38f, 0.f, 0.86f, 0.09f, 1, Accent1, LB1),
                    P(LN, -0.38f, 0.f, 90.f, 0.86f, 0.09f, 1, Accent2, LB1),
                    P(GL, 0.28f, 0.28f, 0.f, 0.45f, 0.45f, 2, Glow, LB1),
                    P(ST, 0.28f, 0.28f, 45.f, 0.22f, 0.22f, 3, Highlight, LB1)
                }},
                {"Artemis Split Pane", Panel, Any, {
                    Halo(1.30f), Outl(),
                    P(SB, 0.f, 0.21f, 0.f, 0.88f, 0.40f, -2, Fill, LB2),
                    P(SB, 0.f, -0.21f, 0.f, 0.88f, 0.40f, -2, Detail, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.90f, 0.08f, 1, Accent1, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.70f, 0.45f, 2, Glow, LB1)
                }},
                {"Artemis Concentric Frame", Panel, Any, {
                    Halo(1.30f), Outl(), Fil(0.86f),
                    P(BV, 0.f, 0.f, 0.f, 0.62f, 0.62f, 0, Outline, LB2),
                    P(BV, 0.f, 0.f, 0.f, 0.50f, 0.50f, 1, Fill, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.55f, 0.55f, 2, Accent2, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.24f, 0.24f, 3, Highlight, LB1)
                }},
                {"Artemis Diagonal Slash", Solid, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(LN, 0.f, 0.f, 45.f, 0.98f, 0.18f, 1, Detail, LB2),
                    P(LN, 0.07f, -0.07f, 45.f, 0.98f, 0.06f, 2, Highlight, LB1),
                    P(ST, -0.26f, 0.26f, 0.f, 0.18f, 0.18f, 3, Accent1, LB1)
                }},
                {"Artemis Crosshair", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(LN, 0.f, 0.f, 0.f, 0.82f, 0.08f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.f, 90.f, 0.82f, 0.08f, 1, Accent1, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.62f, 0.62f, 2, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.26f, 0.26f, 3, Highlight, LB1)
                }},
                {"Artemis Bevel Block", Bevel, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(BV, 0.f, 0.f, 0.f, 0.74f, 0.74f, 0, Detail, LB2),
                    P(LN, 0.f, 0.f, 45.f, 0.86f, 0.07f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.f, -45.f, 0.86f, 0.04f, 2, Highlight, LB1)
                }},
                {"Artemis Pillar Cap", Panel, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(LN, 0.f, 0.f, 90.f, 0.88f, 0.12f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.40f, 0.f, 0.88f, 0.09f, 2, Highlight, LB1),
                    P(LN, 0.f, -0.40f, 0.f, 0.88f, 0.09f, 2, Accent2, LB1)
                }},
                {"Artemis Dual-Tone", Solid, Any, {
                    Halo(1.30f), Outl(),
                    P(SB, -0.21f, 0.f, 0.f, 0.40f, 0.86f, -2, Fill, LB2),
                    P(SB, 0.21f, 0.f, 0.f, 0.40f, 0.86f, -2, Detail, LB2),
                    P(LN, 0.f, 0.f, 90.f, 0.86f, 0.07f, 1, Accent2, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.20f, 0.20f, 2, Highlight, LB1)
                }},
                {"Artemis Top Rim", Overhang, Top, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(BV, 0.f, 0.f, 0.f, 0.80f, 0.80f, 0, Detail, LB2),
                    P(GL, 0.f, 0.35f, 0.f, 0.95f, 0.40f, 2, Glow, LB1),
                    P(RM, 0.f, 0.45f, 0.f, 1.00f, 0.15f, 3, Highlight, LB1)
                }},
                {"Artemis Crown Crest", Overhang, Top, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(LN, -0.22f, 0.50f, 90.f, 0.40f, 0.12f, 1, Accent2, LB1),
                    P(LN, 0.22f, 0.50f, 90.f, 0.40f, 0.12f, 1, Accent2, LB1),
                    P(LN, 0.f, 0.56f, 90.f, 0.52f, 0.15f, 2, Accent1, LB1)
                }},
                {"Artemis Star Matrix", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(ST, 0.f, 0.f, 0.f, 0.46f, 0.46f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.34f, 0.34f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.60f, 0.60f, 3, Glow, LB1)
                }},
                {"Artemis Cyber Grid", Panel, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(LN, -0.22f, 0.f, 90.f, 0.86f, 0.06f, 1, Detail, LB2),
                    P(LN, 0.22f, 0.f, 90.f, 0.86f, 0.06f, 1, Detail, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.86f, 0.07f, 2, Accent1, LB1)
                }},
                {"Artemis Diamond Core", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(BV, 0.f, 0.f, 45.f, 0.56f, 0.56f, 1, Detail, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.58f, 0.58f, 2, Accent2, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.24f, 0.24f, 3, Highlight, LB1)
                }},
                {"Artemis Ceiling Fang", Hanging, Bottom, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(RM, 0.f, -0.44f, 0.f, 1.00f, 0.12f, 1, Accent1, LB1),
                    P(LN, -0.18f, -0.56f, 90.f, 0.46f, 0.13f, 2, Accent2, LB1),
                    P(LN, 0.18f, -0.56f, 90.f, 0.46f, 0.13f, 2, Highlight, LB1)
                }},
                {"Artemis Nebula Tile", Solid, Any, {
                    Halo(1.38f), Outl(), Fil(0.88f),
                    P(GL, -0.14f, 0.12f, 0.f, 0.62f, 0.62f, 1, Accent1, LB1),
                    P(GL, 0.14f, -0.12f, 0.f, 0.62f, 0.62f, 1, Accent2, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.24f, 0.24f, 2, Highlight, LB1)
                }},
            };
            return v;
        }

        inline const std::vector<BlockDesign>& penumbral() {
            static const std::vector<BlockDesign> v = {
                {"Penumbral Steel Bevel", Bevel, Any, {
                    Halo(1.20f), Bas(),
                    P(LN, 0.f, 0.42f, 0.f, 0.94f, 0.09f, 0, Highlight, LB2),
                    P(LN, -0.42f, 0.f, 90.f, 0.94f, 0.09f, 0, Highlight, LB2),
                    P(LN, 0.f, -0.42f, 0.f, 0.94f, 0.09f, 0, Shadow, LB2),
                    Fil(0.70f)
                }},
                {"Penumbral Rivet Plate", Panel, Any, {
                    Halo(1.20f), Bas(), Fil(0.86f),
                    P(LN, 0.f, 0.42f, 0.f, 0.94f, 0.08f, 1, Highlight, LB2),
                    P(ST, -0.28f, 0.28f, 0.f, 0.16f, 0.16f, 2, Highlight, LB1),
                    P(ST, 0.28f, 0.28f, 0.f, 0.16f, 0.16f, 2, Highlight, LB1),
                    P(BV, 0.f, 0.f, 0.f, 0.64f, 0.64f, 0, Detail, LB2)
                }},
                {"Penumbral Hazard Trim", Panel, Any, {
                    Halo(1.25f), Bas(), Fil(0.88f),
                    P(LN, -0.24f, 0.f, 45.f, 0.74f, 0.09f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.f, 45.f, 0.74f, 0.09f, 1, Accent1, LB1),
                    P(LN, 0.24f, 0.f, 45.f, 0.74f, 0.09f, 1, Accent1, LB1)
                }},
                {"Penumbral Vent Core", Core, Any, {
                    Halo(1.25f), Bas(), Fil(0.88f),
                    P(GL, 0.f, 0.f, 0.f, 0.80f, 0.70f, 1, Glow, LB1),
                    P(LN, 0.f, 0.12f, 0.f, 0.70f, 0.13f, 2, Accent1, LB1),
                    P(LN, 0.f, -0.12f, 0.f, 0.70f, 0.13f, 2, Accent1, LB1)
                }},
                {"Penumbral Girder", Bevel, Any, {
                    Halo(1.20f),
                    P(SB, 0.f, 0.24f, 0.f, 0.94f, 0.42f, 0, Base, LB2),
                    P(SB, 0.f, -0.24f, 0.f, 0.94f, 0.42f, 0, Base, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.90f, 0.07f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.24f, 45.f, 0.18f, 0.18f, 2, Highlight, LB1)
                }},
                {"Penumbral Cracked Stone", Fractured, Any, {
                    Halo(1.20f), Bas(), Fil(0.90f),
                    P(LN, -0.10f, 0.16f, 55.f, 0.52f, 0.05f, 1, Shadow, LB1),
                    P(LN, 0.14f, -0.10f, -40.f, 0.46f, 0.05f, 1, Shadow, LB1),
                    P(LN, -0.10f, 0.16f, 55.f, 0.52f, 0.02f, 2, Accent1, LB1)
                }},
                {"Penumbral Bolt Core", Core, Any, {
                    Halo(1.25f), Bas(), Fil(0.84f),
                    P(BV, 0.f, 0.f, 45.f, 0.46f, 0.46f, 1, Highlight, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.62f, 0.62f, 2, Glow, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.24f, 0.24f, 3, Accent1, LB1)
                }},
                {"Penumbral Grate Top", Panel, Top, {
                    Halo(1.20f), Bas(), Fil(0.88f),
                    P(LN, -0.24f, 0.f, 90.f, 0.80f, 0.07f, 1, Shadow, LB2),
                    P(LN, 0.f, 0.f, 90.f, 0.80f, 0.07f, 1, Shadow, LB2),
                    P(LN, 0.24f, 0.f, 90.f, 0.80f, 0.07f, 1, Shadow, LB2),
                    P(RM, 0.f, 0.44f, 0.f, 0.98f, 0.11f, 2, Highlight, LB1)
                }},
                {"Penumbral Conduit", Core, Any, {
                    Halo(1.25f), Bas(), Fil(0.88f),
                    P(GL, 0.f, 0.f, 0.f, 0.85f, 0.58f, 1, Glow, LB1),
                    P(LN, 0.f, 0.f, 0.f, 0.88f, 0.16f, 2, Accent2, LB1),
                    P(LN, 0.f, 0.f, 0.f, 0.84f, 0.06f, 3, Highlight, LB1)
                }},
                {"Penumbral Cross-Brace", Panel, Any, {
                    Halo(1.20f), Bas(), Fil(0.78f, Shadow),
                    P(LN, 0.f, 0.f, 45.f, 0.96f, 0.20f, 1, Base, LB2),
                    P(LN, 0.f, 0.f, -45.f, 0.96f, 0.20f, 1, Base, LB2),
                    P(ST, 0.f, 0.f, 45.f, 0.20f, 0.20f, 3, Accent1, LB1)
                }},
                {"Penumbral Ember Ridge", Overhang, Top, {
                    Halo(1.25f), Bas(), Fil(0.88f),
                    P(GL, 0.f, 0.34f, 0.f, 0.95f, 0.45f, 1, Glow, LB1),
                    P(RM, 0.f, 0.44f, 0.f, 0.98f, 0.13f, 2, Accent1, LB1),
                    P(LN, 0.f, 0.34f, 0.f, 0.90f, 0.06f, 3, Accent2, LB1)
                }},
                {"Penumbral Furnace Core", Core, Any, {
                    Halo(1.30f), Bas(), Fil(0.86f),
                    P(BV, 0.f, 0.f, 0.f, 0.64f, 0.64f, 1, Shadow, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.68f, 0.68f, 2, Accent1, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.26f, 0.26f, 3, Accent2, LB1)
                }},
                {"Penumbral Armor Plate", Solid, Any, {
                    Halo(1.20f), Outl(), Fil(0.88f),
                    P(SB, 0.f, 0.22f, 0.f, 0.84f, 0.38f, 0, Base, LB2),
                    P(LN, 0.f, -0.34f, 0.f, 0.84f, 0.08f, 1, Accent1, LB1)
                }},
                {"Penumbral Piston Tile", Panel, Any, {
                    Halo(1.20f), Bas(), Fil(0.88f),
                    P(LN, -0.20f, 0.f, 90.f, 0.86f, 0.12f, 1, Outline, LB2),
                    P(LN, 0.20f, 0.f, 90.f, 0.86f, 0.12f, 1, Outline, LB2),
                    P(LN, 0.f, 0.f, 90.f, 0.86f, 0.06f, 2, Accent2, LB1)
                }},
                {"Penumbral Ceiling Beam", Hanging, Bottom, {
                    Halo(1.20f), Bas(), Fil(0.88f),
                    P(RM, 0.f, -0.44f, 0.f, 0.98f, 0.12f, 1, Accent1, LB1),
                    P(LN, -0.18f, -0.54f, 90.f, 0.42f, 0.12f, 2, Outline, LB1),
                    P(LN, 0.18f, -0.54f, 90.f, 0.42f, 0.12f, 2, Outline, LB1)
                }},
                {"Penumbral Spark Tile", Solid, Any, {
                    Halo(1.25f), Bas(), Fil(0.88f),
                    P(GL, 0.f, 0.f, 0.f, 0.72f, 0.72f, 1, Glow, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.32f, 0.32f, 2, Accent2, LB1)
                }},
            };
            return v;
        }

                inline const std::vector<BlockDesign>& acheron() {
            static const std::vector<BlockDesign> v = {
                {"Acheron Hell Brick", Panel, Any, {
                    Halo(1.45f), Bas(), Fil(0.88f),
                    P(BV, 0.f, 0.f, 0.f, 0.82f, 0.82f, 0, Shadow, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.94f, 0.08f, 1, Outline, LB2),
                    P(LN, 0.f, 0.22f, 90.f, 0.44f, 0.08f, 1, Outline, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.75f, 0.75f, 2, Accent1, LB1)
                }},
                {"Acheron Cracked Brimstone", Fractured, Any, {
                    Halo(1.45f), Bas(), Fil(0.88f),
                    P(LN, -0.12f, 0.10f, 65.f, 0.62f, 0.08f, 1, Shadow, LB1),
                    P(LN, -0.12f, 0.10f, 65.f, 0.60f, 0.03f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.80f, 0.80f, 2, Accent1, LB1)
                }},
                {"Acheron Blood Spires", Cluster, Top, {
                    Halo(1.45f), Bas(), Fil(0.90f),
                    P(RM, 0.f, 0.44f, 0.f, 0.98f, 0.13f, 1, Accent2, LB1),
                    P(LN, -0.24f, 0.56f, 90.f, 0.48f, 0.15f, 2, Accent2, LB1),
                    P(LN, 0.24f, 0.56f, 90.f, 0.48f, 0.15f, 2, Accent2, LB1),
                    P(LN, 0.f, 0.66f, 90.f, 0.64f, 0.18f, 3, Accent1, LB1),
                    P(GL, 0.f, 0.55f, 0.f, 1.05f, 0.65f, 2, Glow, LB1)
                }},
                {"Acheron Crimson Rune", Core, Any, {
                    Halo(1.50f), Bas(), Fil(0.86f),
                    P(BV, 0.f, 0.f, 45.f, 0.58f, 0.58f, 1, Shadow, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.82f, 0.82f, 2, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.30f, 0.30f, 3, Highlight, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.22f, 0.22f, 4, Accent1, LB1)
                }},
                {"Acheron Iron Cage", Panel, Any, {
                    Halo(1.40f), Bas(), Fil(0.84f),
                    P(LN, -0.34f, 0.f, 90.f, 0.94f, 0.09f, 1, Outline, LB2),
                    P(LN, 0.34f, 0.f, 90.f, 0.94f, 0.09f, 1, Outline, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.94f, 0.11f, 2, Accent1, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.70f, 0.45f, 3, Glow, LB1)
                }},
                {"Acheron Abyssal Smoke", Overhang, Top, {
                    Halo(1.45f), Bas(), Fil(0.88f),
                    P(CL, 0.f, 0.40f, 0.f, 0.88f, 0.30f, 1, Shadow, LB2),
                    P(GL, 0.f, 0.36f, 0.f, 1.05f, 0.55f, 2, Accent1, LB1),
                    P(RM, 0.f, 0.45f, 0.f, 0.98f, 0.14f, 3, Highlight, LB1)
                }},
                {"Acheron Spike Crest", Cluster, Top, {
                    Halo(1.45f), Bas(), Fil(0.90f),
                    P(LN, -0.26f, 0.52f, 90.f, 0.42f, 0.14f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.58f, 90.f, 0.50f, 0.16f, 2, Highlight, LB1),
                    P(LN, 0.26f, 0.52f, 90.f, 0.42f, 0.14f, 1, Accent1, LB1),
                    P(GL, 0.f, 0.48f, 0.f, 0.95f, 0.50f, 1, Glow, LB1)
                }},
                {"Acheron Magma Vein", Fractured, Any, {
                    Halo(1.45f), Bas(), Fil(0.86f),
                    P(GL, 0.f, 0.f, 0.f, 0.85f, 0.65f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.f, 35.f, 0.84f, 0.07f, 2, Accent2, LB1),
                    P(LN, 0.14f, 0.10f, -30.f, 0.40f, 0.05f, 3, Highlight, LB1)
                }},
                {"Acheron Dark Plate", Solid, Any, {
                    Halo(1.45f), Outl(), Fil(0.90f),
                    P(SB, 0.f, 0.24f, 0.f, 0.84f, 0.36f, 1, Shadow, LB2),
                    P(LN, 0.f, -0.36f, 0.f, 0.86f, 0.10f, 2, Accent1, LB1),
                    P(GL, 0.f, -0.32f, 0.f, 0.85f, 0.40f, 2, Glow, LB1)
                }},
                {"Acheron Altar Core", Core, Top, {
                    Halo(1.45f), Bas(), Fil(0.86f),
                    P(BV, 0.f, 0.08f, 45.f, 0.42f, 0.42f, 1, Accent1, LB2),
                    P(ST, 0.f, 0.08f, 45.f, 0.24f, 0.24f, 2, Highlight, LB1),
                    P(RM, 0.f, 0.45f, 0.f, 0.96f, 0.12f, 2, Accent2, LB1),
                    P(GL, 0.f, 0.20f, 0.f, 0.90f, 0.60f, 1, Glow, LB1)
                }},
                {"Acheron Ceiling Fangs", Hanging, Bottom, {
                    Halo(1.45f), Bas(), Fil(0.88f),
                    P(RM, 0.f, -0.44f, 0.f, 0.98f, 0.13f, 1, Accent2, LB1),
                    P(LN, -0.18f, -0.60f, 90.f, 0.56f, 0.16f, 2, Accent1, LB1),
                    P(LN, 0.18f, -0.56f, 90.f, 0.48f, 0.14f, 2, Highlight, LB1),
                    P(GL, 0.f, -0.52f, 0.f, 0.95f, 0.55f, 1, Glow, LB1)
                }},
                {"Acheron Blood Cross", Core, Any, {
                    Halo(1.45f), Bas(), Fil(0.86f),
                    P(LN, 0.f, 0.f, 0.f, 0.86f, 0.09f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.f, 90.f, 0.86f, 0.09f, 1, Accent1, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.78f, 0.78f, 2, Glow, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.24f, 0.24f, 3, Highlight, LB1)
                }},
                {"Acheron Obsidian Slab", Panel, Any, {
                    Halo(1.40f), Bas(),
                    P(SB, 0.f, 0.20f, 0.f, 0.88f, 0.40f, -2, Shadow, LB2),
                    P(SB, 0.f, -0.20f, 0.f, 0.88f, 0.40f, -2, Fill, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.90f, 0.08f, 1, Accent1, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.85f, 0.40f, 2, Glow, LB1)
                }},
                {"Acheron Crimson Slash", Solid, Any, {
                    Halo(1.45f), Bas(), Fil(0.88f),
                    P(LN, 0.f, 0.f, 45.f, 0.98f, 0.16f, 1, Accent2, LB1),
                    P(LN, 0.f, 0.f, 45.f, 0.98f, 0.06f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.75f, 0.75f, 2, Glow, LB1)
                }},
                {"Acheron Infernal Core", Core, Any, {
                    Halo(1.50f), Outl(), Fil(0.86f),
                    P(GL, 0.f, 0.f, 0.f, 0.85f, 0.85f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.36f, 0.36f, 2, Highlight, LB1)
                }},
                {"Acheron Brimstone Rim", Overhang, Top, {
                    Halo(1.45f), Bas(), Fil(0.88f),
                    P(BV, 0.f, 0.f, 0.f, 0.80f, 0.80f, 0, Shadow, LB2),
                    P(GL, 0.f, 0.36f, 0.f, 0.95f, 0.45f, 1, Accent1, LB1),
                    P(RM, 0.f, 0.45f, 0.f, 1.00f, 0.15f, 2, Highlight, LB1)
                }},
            };
            return v;
        }


        inline const std::vector<BlockDesign>& amethyst() {
            static const std::vector<BlockDesign> v = {
                {"Amethyst Crystal Cluster", Cluster, Top, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(LN, -0.24f, 0.54f, 76.f, 0.52f, 0.15f, 1, Base, LB1),
                    P(LN, 0.f, 0.62f, 90.f, 0.66f, 0.18f, 2, Accent1, LB1),
                    P(LN, 0.24f, 0.54f, 104.f, 0.52f, 0.15f, 1, Accent2, LB1),
                    P(GL, 0.f, 0.45f, 0.f, 0.90f, 0.45f, 2, Glow, LB1),
                    P(ST, 0.f, 0.42f, 0.f, 0.22f, 0.22f, 3, Highlight, LB1)
                }},
                {"Amethyst Spire Peak", Cluster, Top, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(LN, 0.f, 0.66f, 90.f, 0.74f, 0.20f, 1, Base, LB1),
                    P(LN, -0.02f, 0.64f, 90.f, 0.68f, 0.07f, 2, Highlight, LB1),
                    P(ST, 0.f, 0.28f, 45.f, 0.22f, 0.22f, 3, Accent2, LB1)
                }},
                {"Amethyst Geode Core", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.86f),
                    P(BV, 0.f, 0.f, 45.f, 0.58f, 0.58f, 1, Shadow, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.68f, 0.68f, 2, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.26f, 0.26f, 3, Highlight, LB1)
                }},
                {"Amethyst Prism Block", Fractured, Any, {
                    Halo(1.30f), Bas(),
                    P(BV, -0.12f, 0.12f, 20.f, 0.58f, 0.58f, 0, Accent1, LB2),
                    P(BV, 0.12f, -0.12f, -20.f, 0.58f, 0.58f, 0, Accent2, LB2),
                    P(LN, 0.f, 0.f, 45.f, 0.88f, 0.06f, 2, Highlight, LB1)
                }},
                {"Amethyst Rim Facet", Bevel, Any, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(RM, 0.f, 0.44f, 0.f, 0.96f, 0.11f, 1, Highlight, LB1),
                    P(RM, -0.44f, 0.f, 90.f, 0.96f, 0.09f, 1, Accent2, LB1),
                    P(LN, 0.08f, -0.08f, 45.f, 0.80f, 0.16f, 0, Accent1, LB2)
                }},
                {"Amethyst Shard Pair", Cluster, Top, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(LN, -0.18f, 0.56f, 80.f, 0.56f, 0.16f, 1, Accent1, LB1),
                    P(LN, 0.20f, 0.52f, 102.f, 0.50f, 0.15f, 1, Accent2, LB1),
                    P(RM, 0.f, 0.44f, 0.f, 0.96f, 0.11f, 2, Detail, LB1)
                }},
                {"Amethyst Magenta Vein", Fractured, Any, {
                    Halo(1.30f), Bas(), Fil(0.86f),
                    P(LN, 0.f, 0.f, 48.f, 0.86f, 0.07f, 1, Accent1, LB1),
                    P(LN, 0.10f, 0.10f, -25.f, 0.48f, 0.05f, 1, Accent1, LB1),
                    P(ST, 0.18f, 0.18f, 45.f, 0.22f, 0.22f, 2, Highlight, LB1)
                }},
                {"Amethyst Royal Wall", Panel, Any, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(SB, -0.18f, 0.18f, 0.f, 0.44f, 0.44f, 0, Accent2, LB2),
                    P(SB, 0.18f, -0.18f, 0.f, 0.44f, 0.44f, 0, Base, LB2),
                    P(LN, 0.f, 0.f, 45.f, 0.86f, 0.06f, 2, Highlight, LB1)
                }},
                {"Amethyst Hanging Crystal", Hanging, Bottom, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(LN, -0.18f, -0.58f, 90.f, 0.54f, 0.15f, 1, Base, LB1),
                    P(LN, 0.14f, -0.64f, 90.f, 0.64f, 0.17f, 2, Accent1, LB1),
                    P(LN, 0.30f, -0.50f, 90.f, 0.44f, 0.13f, 1, Accent2, LB1)
                }},
                {"Amethyst Floor Bloom", Cluster, Top, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(LN, -0.24f, 0.48f, 68.f, 0.46f, 0.14f, 1, Accent2, LB1),
                    P(LN, 0.f, 0.56f, 90.f, 0.56f, 0.16f, 2, Accent1, LB1),
                    P(LN, 0.24f, 0.48f, 112.f, 0.46f, 0.14f, 1, Accent2, LB1)
                }},
                {"Amethyst Star Cluster", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(ST, 0.f, 0.f, 0.f, 0.44f, 0.44f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.32f, 0.32f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.65f, 0.65f, 3, Glow, LB1)
                }},
                {"Amethyst Crystal Lattice", Panel, Any, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(LN, -0.20f, 0.f, 90.f, 0.86f, 0.06f, 1, Accent2, LB2),
                    P(LN, 0.20f, 0.f, 90.f, 0.86f, 0.06f, 1, Accent2, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.86f, 0.07f, 2, Highlight, LB1)
                }},
                {"Amethyst Violet Glow", Solid, Any, {
                    Halo(1.38f), Outl(), Fil(0.88f),
                    P(GL, -0.14f, 0.12f, 0.f, 0.64f, 0.64f, 1, Accent1, LB1),
                    P(GL, 0.14f, -0.12f, 0.f, 0.64f, 0.64f, 1, Accent2, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.26f, 0.26f, 2, Highlight, LB1)
                }},
                {"Amethyst Split Crystal", Panel, Any, {
                    Halo(1.30f), Outl(),
                    P(SB, 0.f, 0.20f, 0.f, 0.88f, 0.40f, -2, Detail, LB2),
                    P(SB, 0.f, -0.20f, 0.f, 0.88f, 0.40f, -2, Fill, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.90f, 0.07f, 1, Accent1, LB1)
                }},
                {"Amethyst Ceiling Gem", Hanging, Bottom, {
                    Halo(1.30f), Bas(), Fil(0.88f),
                    P(RM, 0.f, -0.44f, 0.f, 0.98f, 0.12f, 1, Accent2, LB1),
                    P(BV, 0.f, -0.48f, 45.f, 0.34f, 0.34f, 2, Accent1, LB1),
                    P(ST, 0.f, -0.48f, 0.f, 0.20f, 0.20f, 3, Highlight, LB1)
                }},
                {"Amethyst Crown Crest", Overhang, Top, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(CL, 0.f, 0.40f, 0.f, 0.82f, 0.24f, 1, Detail, LB1),
                    P(RM, 0.f, 0.45f, 0.f, 0.98f, 0.14f, 2, Highlight, LB1)
                }},
            };
            return v;
        }
        inline const std::vector<BlockDesign>& thinkingSpaceII() {
            static const std::vector<BlockDesign> v = {
                {"TS2 Void Nebula", Solid, Any, {
                    Halo(1.40f), Outl(), Fil(0.88f),
                    P(GL, -0.14f, 0.10f, 0.f, 0.65f, 0.65f, 0, Accent1, LB2),
                    P(GL, 0.16f, -0.12f, 0.f, 0.65f, 0.65f, 0, Accent2, LB2),
                    P(ST, 0.22f, 0.24f, 45.f, 0.24f, 0.24f, 2, Highlight, LB1)
                }},
                {"TS2 Neon Frame", Solid, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(BV, 0.f, 0.f, 0.f, 0.68f, 0.68f, 0, Accent1, LB2),
                    P(SB, 0.f, 0.f, 0.f, 0.56f, 0.56f, 1, Fill, LB2),
                    P(ST, 0.f, 0.f, 0.f, 0.22f, 0.22f, 2, Highlight, LB1)
                }},
                {"TS2 Orbit Ring", Core, Any, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(BV, 0.f, 0.f, 45.f, 0.64f, 0.64f, 0, Outline, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.60f, 0.60f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.24f, 0.24f, 2, Highlight, LB1)
                }},
                {"TS2 Starlight Cross", Core, Any, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(LN, 0.f, 0.f, 0.f, 0.84f, 0.08f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.f, 90.f, 0.84f, 0.08f, 1, Accent2, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.26f, 0.26f, 2, Highlight, LB1)
                }},
                {"TS2 Galactic Prism", Fractured, Any, {
                    Halo(1.30f), Bas(),
                    P(BV, -0.14f, 0.14f, 22.f, 0.60f, 0.60f, 0, Accent1, LB2),
                    P(BV, 0.14f, -0.14f, -22.f, 0.60f, 0.60f, 0, Detail, LB2),
                    P(LN, 0.f, 0.f, 45.f, 0.86f, 0.06f, 2, Highlight, LB1)
                }},
                {"TS2 Cyber Horizon", Panel, Any, {
                    Halo(1.30f), Outl(), Fil(0.86f),
                    P(LN, 0.f, 0.20f, 0.f, 0.86f, 0.10f, 1, Accent1, LB1),
                    P(LN, 0.f, -0.20f, 0.f, 0.86f, 0.10f, 1, Accent2, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.24f, 0.24f, 2, Highlight, LB1)
                }},
                {"TS2 Cosmic Spire", Cluster, Top, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(LN, -0.24f, 0.52f, 90.f, 0.44f, 0.14f, 1, Accent2, LB1),
                    P(LN, 0.24f, 0.52f, 90.f, 0.44f, 0.14f, 1, Accent1, LB1),
                    P(LN, 0.f, 0.60f, 90.f, 0.58f, 0.17f, 2, Highlight, LB1)
                }},
                {"TS2 Void Lattice", Panel, Any, {
                    Halo(1.30f), Outl(), Fil(0.90f),
                    P(LN, -0.24f, 0.f, 90.f, 0.86f, 0.06f, 1, Detail, LB2),
                    P(LN, 0.24f, 0.f, 90.f, 0.86f, 0.06f, 1, Detail, LB2),
                    P(LN, 0.f, 0.f, 0.f, 0.86f, 0.08f, 2, Accent1, LB1)
                }},
                {"TS2 Quasar Core", Core, Any, {
                    Halo(1.40f), Outl(), Fil(0.86f),
                    P(BV, 0.f, 0.f, 45.f, 0.50f, 0.50f, 1, Accent2, LB2),
                    P(GL, 0.f, 0.f, 0.f, 0.62f, 0.62f, 2, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.24f, 0.24f, 3, Highlight, LB1)
                }},
                {"TS2 Nebula Edge", Bevel, Any, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(RM, 0.f, 0.43f, 0.f, 0.90f, 0.11f, 1, Accent1, LB1),
                    P(RM, 0.f, -0.43f, 0.f, 0.90f, 0.11f, 1, Accent2, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.22f, 0.22f, 2, Highlight, LB1)
                }},
                {"TS2 Supernova Tile", Core, Any, {
                    Halo(1.40f), Outl(), Fil(0.86f),
                    P(ST, 0.f, 0.f, 0.f, 0.48f, 0.48f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.f, 45.f, 0.36f, 0.36f, 2, Highlight, LB1),
                    P(GL, 0.f, 0.f, 0.f, 0.65f, 0.65f, 3, Glow, LB1)
                }},
                {"TS2 Astral Split", Panel, Any, {
                    Halo(1.30f), Outl(),
                    P(SB, -0.21f, 0.f, 0.f, 0.40f, 0.86f, -2, Fill, LB2),
                    P(SB, 0.21f, 0.f, 0.f, 0.40f, 0.86f, -2, Detail, LB2),
                    P(LN, 0.f, 0.f, 90.f, 0.86f, 0.07f, 1, Accent1, LB1)
                }},
                {"TS2 Dark Matter Slash", Solid, Any, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(LN, 0.f, 0.f, 45.f, 0.96f, 0.15f, 1, Accent2, LB1),
                    P(LN, 0.f, 0.f, 45.f, 0.96f, 0.05f, 2, Highlight, LB1)
                }},
                {"TS2 Ceiling Emitter", Hanging, Bottom, {
                    Halo(1.30f), Outl(), Fil(0.88f),
                    P(RM, 0.f, -0.44f, 0.f, 0.98f, 0.12f, 1, Accent1, LB1),
                    P(LN, -0.18f, -0.56f, 90.f, 0.48f, 0.14f, 2, Accent2, LB1),
                    P(LN, 0.18f, -0.56f, 90.f, 0.48f, 0.14f, 2, Highlight, LB1)
                }},
                {"TS2 Pulsar Crest", Overhang, Top, {
                    Halo(1.35f), Outl(), Fil(0.88f),
                    P(GL, 0.f, 0.35f, 0.f, 0.95f, 0.45f, 1, Glow, LB1),
                    P(RM, 0.f, 0.45f, 0.f, 0.98f, 0.14f, 2, Highlight, LB1)
                }},
                {"TS2 Warp Core", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.86f),
                    P(BV, 0.f, 0.f, 0.f, 0.64f, 0.64f, 0, Detail, LB2),
                    P(BV, 0.f, 0.f, 45.f, 0.42f, 0.42f, 1, Accent1, LB1),
                    P(ST, 0.f, 0.f, 0.f, 0.24f, 0.24f, 2, Highlight, LB1)
                }},
            };
            return v;
        }

    } // namespace lib

    inline std::span<const BlockDesign> designsFor(StyleId id) {
        switch (id) {
            case StyleId::SnowGlacial:      return lib::snowGlacial();
            case StyleId::Artemis13:        return lib::artemis13();
            case StyleId::Penumbral:        return lib::penumbral();
            case StyleId::Acheron:          return lib::acheron();
            case StyleId::Amethyst:         return lib::amethyst();
            case StyleId::ThinkingSpaceII:  return lib::thinkingSpaceII();
            default:                        return {};
        }
    }

    inline std::string validateLibrary() {
        for (int i = 0; i < kStyleCount; ++i) {
            auto id = static_cast<StyleId>(i);
            auto designs = designsFor(id);
            if (designs.size() < 16) {
                return std::string(getPreset(id).displayName) + ": fewer than 16 designs";
            }
            for (auto const& d : designs) {
                if (d.parts.size() < 3 || d.parts.size() > 8) {
                    return std::string(getPreset(id).displayName) + " / " + d.name + ": part count must be 3..8";
                }
                for (auto const& p : d.parts) {
                    if (p.scaleX <= 0.f || p.scaleY <= 0.f) {
                        return std::string(getPreset(id).displayName) + " / " + d.name + ": non-positive scale";
                    }
                }
            }
        }
        return {};
    }

} // namespace adm
