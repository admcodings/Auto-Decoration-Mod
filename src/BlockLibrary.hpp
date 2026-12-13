#pragma once

#include "Presets.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace adm {

    namespace Obj {
        inline constexpr int Block1     = 1;
        inline constexpr int Slab       = 40;
        inline constexpr int Spike      = 8;
        inline constexpr int SpikeSmall = 39;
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

        constexpr int B1 = Obj::Block1;
        constexpr int SL = Obj::Slab;
        constexpr int SP = Obj::Spike;
        constexpr int SS = Obj::SpikeSmall;

        constexpr Part P(int id, float x, float y, float rot, float sx, float sy,
                         int z, Slot color, int layer = LB2,
                         uint8_t flags = FlagNone, Slot detail = Slot::Count) {
            return Part{id, x, y, rot, sx, sy, z, layer, color, detail, flags};
        }

        constexpr Part Halo(float s = 1.35f) { return P(B1, 0, 0, 0, s, s, -8, Glow, LB4); }
        constexpr Part Outl(float s = 1.0f)  { return P(B1, 0, 0, 0, s, s, -3, Outline, LB3); }
        constexpr Part Fil(float s = 0.84f, Slot c = Fill) { return P(B1, 0, 0, 0, s, s, -2, c, LB2); }
        constexpr Part Bas(float s = 1.0f)   { return P(B1, 0, 0, 0, s, s, -3, Base, LB3); }

        // 1. ARTEMIS 13
        inline const std::vector<BlockDesign>& artemis13() {
            static const std::vector<BlockDesign> v = {
                {"Glossy Core Block", Solid, Any, {
                    Halo(1.35f), Outl(), Fil(0.84f),
                    P(SL, 0, 0.24f, 0, 0.74f, 0.5f, 1, Detail, LB2),
                    P(SL, 0, -0.41f, 0, 0.80f, 0.16f, 2, Accent1, LB1)
                }},
                {"Electric Rim Plate", Bevel, Any, {
                    Halo(1.3f), Outl(), Fil(0.86f),
                    P(SL, 0, 0.43f, 0, 0.86f, 0.14f, 1, Accent1, LB1),
                    P(SL, -0.43f, 0, 90, 0.86f, 0.14f, 1, Accent2, LB1),
                    P(B1, 0.37f, 0.37f, 45, 0.12f, 0.12f, 3, Highlight, LB1)
                }},
                {"Twin Slab Stack", Panel, Any, {
                    Halo(1.3f), Outl(),
                    P(SL, 0, 0.25f, 0, 0.90f, 0.80f, -2, Fill, LB2),
                    P(SL, 0, -0.25f, 0, 0.90f, 0.80f, -2, Detail, LB2),
                    P(SL, 0, 0, 0, 0.96f, 0.08f, 1, Accent1, LB1)
                }},
                {"Sharp Concentric Frame", Panel, Any, {
                    Halo(1.3f), Outl(), Fil(0.80f),
                    P(B1, 0, 0, 0, 0.56f, 0.56f, 0, Outline, LB2),
                    P(B1, 0, 0, 0, 0.50f, 0.50f, 1, Fill, LB2),
                    P(B1, 0, 0, 45, 0.16f, 0.16f, 3, Accent2, LB1)
                }},
                {"Diagonal Gloss Block", Solid, Any, {
                    Halo(1.3f), Outl(), Fil(0.86f),
                    P(SL, 0, 0, 45, 1.2f, 0.22f, 1, Detail, LB2),
                    P(SL, 0.10f, -0.10f, 45, 1.2f, 0.07f, 2, Highlight, LB1)
                }},
                {"Crosshair Panel", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.84f),
                    P(SL, 0, 0, 0, 0.80f, 0.10f, 1, Accent1, LB1),
                    P(SL, 0, 0, 90, 0.80f, 0.10f, 1, Accent1, LB1),
                    P(B1, 0, 0, 45, 0.34f, 0.34f, 2, Glow, LB2),
                    P(B1, 0, 0, 45, 0.18f, 0.18f, 3, Highlight, LB1)
                }},
                {"Chamfered Plate", Bevel, Any, {
                    Halo(1.3f), Outl(), Fil(0.88f),
                    P(B1, 0.5f, 0.5f, 45, 0.30f, 0.30f, 2, Shadow, LB1),
                    P(B1, -0.5f, -0.5f, 45, 0.30f, 0.30f, 2, Shadow, LB1),
                    P(SL, 0, 0, 45, 0.90f, 0.08f, 1, Accent1, LB2)
                }},
                {"Spike Crown Edge", Cluster, Top, {
                    Halo(1.3f), Outl(), Fil(0.86f),
                    P(SS, -0.28f, 0.62f, 0, 0.45f, 0.50f, -1, Outline, LB3),
                    P(SS, 0.28f, 0.62f, 0, 0.45f, 0.50f, -1, Outline, LB3),
                    P(SS, 0, 0.70f, 0, 0.50f, 0.80f, 0, Accent1, LB2)
                }},
                {"Neon Pillar Cap", Panel, Any, {
                    Halo(1.3f), Outl(), Fil(0.86f),
                    P(SL, 0, 0, 90, 0.90f, 0.14f, 1, Accent1, LB1),
                    P(SL, 0, 0.44f, 0, 0.90f, 0.12f, 2, Highlight, LB1),
                    P(SL, 0, -0.44f, 0, 0.90f, 0.12f, 2, Accent2, LB1)
                }},
                {"Dual-Tone Split", Solid, Any, {
                    Halo(1.3f), Outl(),
                    P(B1, -0.22f, 0, 0, 0.38f, 0.84f, -2, Fill, LB2),
                    P(B1, 0.22f, 0, 0, 0.38f, 0.84f, -2, Detail, LB2),
                    P(SL, 0, 0, 90, 0.84f, 0.06f, 1, Accent2, LB1)
                }},
            };
            return v;
        }

        // 2. PENUMBRAL
        inline const std::vector<BlockDesign>& penumbral() {
            static const std::vector<BlockDesign> v = {
                {"Beveled Steel Plate", Bevel, Any, {
                    Bas(),
                    P(SL, 0, 0.44f, 0, 1.00f, 0.12f, 0, Highlight, LB2),
                    P(SL, -0.44f, 0, 90, 1.00f, 0.12f, 0, Highlight, LB2),
                    P(SL, 0, -0.44f, 0, 1.00f, 0.12f, 0, Shadow, LB2),
                    P(SL, 0.44f, 0, 90, 1.00f, 0.12f, 0, Shadow, LB2),
                    Fil(0.62f)
                }},
                {"Riveted Panel", Panel, Any, {
                    Bas(), Fil(0.80f),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 1, Highlight, LB2),
                    P(B1, -0.32f, 0.32f, 45, 0.10f, 0.10f, 2, Highlight, LB1),
                    P(B1, 0.32f, 0.32f, 45, 0.10f, 0.10f, 2, Highlight, LB1),
                    P(B1, -0.32f, -0.32f, 45, 0.10f, 0.10f, 2, Shadow, LB1)
                }},
                {"Hazard Strip Block", Panel, Any, {
                    Halo(1.15f), Bas(), Fil(0.84f),
                    P(SL, -0.30f, 0, 45, 0.80f, 0.12f, 1, Accent1, LB1),
                    P(SL, 0, 0, 45, 0.80f, 0.12f, 1, Accent1, LB1),
                    P(SL, 0.30f, 0, 45, 0.80f, 0.12f, 1, Accent1, LB1)
                }},
                {"Glowing Vent Slit", Core, Any, {
                    Bas(), Fil(0.86f),
                    P(SL, 0, 0, 0, 0.85f, 0.70f, -1, Glow, LB4),
                    P(SL, 0, 0.12f, 0, 0.70f, 0.18f, 1, Accent1, LB1),
                    P(SL, 0, -0.12f, 0, 0.70f, 0.18f, 1, Accent1, LB1),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 2, Highlight, LB2)
                }},
                {"Stacked Girder", Bevel, Any, {
                    P(SL, 0, 0.38f, 0, 1.00f, 0.50f, 0, Base, LB2),
                    P(SL, 0, -0.38f, 0, 1.00f, 0.50f, 0, Base, LB2),
                    P(B1, 0, 0, 0, 0.35f, 0.80f, -1, Fill, LB2),
                    P(B1, 0, 0.38f, 45, 0.12f, 0.12f, 2, Highlight, LB1),
                    P(SL, 0, 0, 90, 0.60f, 0.06f, 1, Accent1, LB1)
                }},
                {"Cracked Concrete", Fractured, Any, {
                    Bas(), Fil(0.90f),
                    P(SL, -0.10f, 0.20f, 60, 0.50f, 0.05f, 1, Shadow, LB1),
                    P(SL, 0.15f, -0.10f, -40, 0.45f, 0.05f, 1, Shadow, LB1),
                    P(SL, 0.05f, 0.30f, 20, 0.25f, 0.04f, 1, Shadow, LB1),
                    P(SL, -0.10f, 0.20f, 60, 0.50f, 0.02f, 2, Accent1, LB1)
                }},
                {"Heavy Bolt Block", Core, Any, {
                    Bas(), Fil(0.80f),
                    P(B1, 0, 0, 45, 0.36f, 0.36f, 1, Highlight, LB2),
                    P(B1, 0, 0, 45, 0.24f, 0.24f, 2, Shadow, LB2),
                    P(B1, 0, 0, 45, 0.12f, 0.12f, 3, Accent1, LB1),
                    P(B1, 0, 0, 0, 0.60f, 0.60f, -1, Glow, LB4)
                }},
                {"Grated Floor Plate", Panel, Top, {
                    Bas(), Fil(0.86f),
                    P(SL, -0.25f, 0, 90, 0.80f, 0.08f, 1, Shadow, LB2),
                    P(SL, 0, 0, 90, 0.80f, 0.08f, 1, Shadow, LB2),
                    P(SL, 0.25f, 0, 90, 0.80f, 0.08f, 1, Shadow, LB2),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 2, Highlight, LB2),
                    P(SL, 0, -0.45f, 0, 0.90f, 0.06f, 2, Accent1, LB1)
                }},
                {"Power Conduit", Core, Any, {
                    Bas(), Fil(0.86f),
                    P(SL, 0, 0, 0, 1.00f, 0.60f, -1, Glow, LB4),
                    P(SL, 0, 0, 0, 0.90f, 0.22f, 1, Accent2, LB1),
                    P(SL, 0, 0, 0, 0.85f, 0.08f, 2, Highlight, LB1),
                    P(B1, -0.42f, 0, 45, 0.14f, 0.14f, 3, Accent1, LB1)
                }},
                {"Cross-Brace Frame", Panel, Any, {
                    Bas(), Fil(0.70f, Shadow),
                    P(SL, 0, 0, 45, 1.10f, 0.30f, 1, Base, LB2),
                    P(SL, 0, 0, -45, 1.10f, 0.30f, 1, Base, LB2),
                    P(B1, 0, 0, 45, 0.16f, 0.16f, 3, Accent1, LB1),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 2, Highlight, LB2)
                }},
            };
            return v;
        }

        // 3. ACHERON
        inline const std::vector<BlockDesign>& acheron() {
            static const std::vector<BlockDesign> v = {
                {"Charcoal Brick Block", Panel, Any, {
                    Halo(1.5f), Bas(),
                    P(SL, 0, 0, 0, 1.00f, 0.10f, 1, Shadow, LB2),
                    P(SL, 0, 0.25f, 90, 0.50f, 0.10f, 1, Shadow, LB2),
                    P(SL, 0.25f, -0.25f, 90, 0.50f, 0.10f, 1, Shadow, LB2),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 2, Outline, LB2)
                }},
                {"Cracked Brick Block", Fractured, Any, {
                    Halo(1.5f), Bas(),
                    P(SL, 0, 0, 0, 1.00f, 0.10f, 1, Shadow, LB2),
                    P(SL, 0, 0.25f, 90, 0.50f, 0.10f, 1, Shadow, LB2),
                    P(SL, 0.25f, -0.25f, 90, 0.50f, 0.10f, 1, Shadow, LB2),
                    P(SL, -0.15f, 0.10f, 70, 0.60f, 0.06f, 2, Shadow, LB1),
                    P(SL, -0.15f, 0.10f, 70, 0.60f, 0.02f, 3, Accent2, LB1)
                }},
                {"Blood Spike Cluster", Cluster, Top, {
                    Halo(1.5f), Bas(), Fil(0.90f),
                    P(SP, -0.28f, 0.84f, -8, 0.35f, 0.70f, -1, Accent2, LB3),
                    P(SP, 0.28f, 0.84f, 8, 0.35f, 0.70f, -1, Accent2, LB3),
                    P(SP, 0, 0.95f, 0, 0.45f, 0.90f, 0, Accent1, LB2)
                }},
                {"Orb Socket Block", Core, Any, {
                    Halo(1.5f), Bas(), Fil(0.86f),
                    P(B1, 0, 0, 45, 0.52f, 0.52f, 1, Shadow, LB2),
                    P(B1, 0, 0, 45, 0.34f, 0.34f, 2, Accent1, LB1),
                    P(B1, 0, 0, 45, 0.16f, 0.16f, 3, Highlight, LB1)
                }},
                {"Hell Pillar", Panel, Any, {
                    Halo(1.5f), Bas(), Fil(0.84f),
                    P(SL, -0.36f, 0, 90, 1.00f, 0.10f, 1, Outline, LB2),
                    P(SL, 0.36f, 0, 90, 1.00f, 0.10f, 1, Outline, LB2),
                    P(SL, 0, 0, 0, 1.00f, 0.12f, 2, Accent2, LB1)
                }},
                {"Bleeding Edge", Overhang, Top, {
                    Halo(1.5f), Bas(),
                    P(SL, 0, 0.38f, 0, 1.00f, 0.50f, 0, Accent2, LB2),
                    P(SP, -0.30f, 0.03f, 180, 0.20f, 0.45f, 1, Accent2, LB2),
                    P(SP, 0.05f, 0.06f, 180, 0.16f, 0.35f, 1, Accent1, LB2),
                    P(SP, 0.32f, -0.02f, 180, 0.22f, 0.55f, 1, Accent2, LB2)
                }},
                {"Spike Row Edge", Cluster, Top, {
                    Halo(1.5f), Bas(), Fil(0.90f),
                    P(SS, -0.375f, 0.60f, 0, 0.25f, 0.45f, -1, Accent1, LB3),
                    P(SS, -0.125f, 0.60f, 0, 0.25f, 0.45f, -1, Accent1, LB3),
                    P(SS, 0.125f, 0.60f, 0, 0.25f, 0.45f, -1, Accent1, LB3),
                    P(SS, 0.375f, 0.60f, 0, 0.25f, 0.45f, -1, Accent1, LB3)
                }},
                {"Ember Vein Block", Fractured, Any, {
                    Halo(1.5f), Bas(), Fil(0.86f),
                    P(SL, 0, 0, 35, 0.80f, 0.20f, -1, Glow, LB4),
                    P(SL, 0, 0, 35, 0.80f, 0.05f, 1, Accent1, LB1),
                    P(SL, 0.15f, 0.12f, -30, 0.35f, 0.04f, 1, Accent2, LB1)
                }},
                {"Dark Glow Plate", Solid, Any, {
                    Halo(1.7f), Outl(), Fil(0.90f),
                    P(SL, 0, 0.30f, 0, 0.90f, 0.40f, 1, Shadow, LB2),
                    P(SL, 0, -0.42f, 0, 0.90f, 0.10f, 2, Accent1, LB1)
                }},
                {"Crimson Orb Pedestal", Core, Top, {
                    Halo(1.5f),
                    P(SL, 0, -0.25f, 0, 1.00f, 1.00f, 0, Base, LB2),
                    P(SL, 0, 0.12f, 0, 0.70f, 0.50f, 0, Fill, LB2),
                    P(B1, 0, 0.45f, 45, 0.34f, 0.34f, 1, Accent1, LB2),
                    P(B1, 0, 0.45f, 45, 0.14f, 0.14f, 2, Highlight, LB1),
                    P(SL, 0, -0.45f, 0, 1.00f, 0.10f, 2, Accent2, LB1)
                }},
            };
            return v;
        }

        // 4. AMETHYST
        inline const std::vector<BlockDesign>& amethyst() {
            static const std::vector<BlockDesign> v = {
                {"Faceted Crystal Cluster", Cluster, Top, {
                    Halo(1.3f), Fil(1.0f, Fill),
                    P(SP, -0.28f, 0.78f, -18, 0.40f, 0.90f, -1, Base, LB3),
                    P(SP, 0, 0.90f, 0, 0.50f, 1.10f, 0, Accent1, LB2),
                    P(SP, 0.28f, 0.78f, 18, 0.40f, 0.90f, -1, Accent2, LB3),
                    P(SP, 0.04f, 0.95f, 0, 0.12f, 1.00f, 1, Highlight, LB1),
                    P(B1, 0, 0.30f, 45, 0.16f, 0.16f, 2, Highlight, LB1)
                }},
                {"Crystal Spire", Cluster, Top, {
                    Halo(1.3f), Fil(1.0f, Fill),
                    P(SP, 0, 1.30f, 0, 0.60f, 1.60f, 0, Base, LB2),
                    P(SP, 0.10f, 1.25f, 0, 0.30f, 1.50f, 1, Shadow, LB2),
                    P(SP, -0.04f, 1.30f, 0, 0.10f, 1.40f, 2, Highlight, LB1),
                    P(B1, 0, 0.45f, 45, 0.20f, 0.20f, 3, Accent2, LB1)
                }},
                {"Geode Cavity Block", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.86f),
                    P(B1, 0, 0, 45, 0.60f, 0.60f, 1, Shadow, LB2),
                    P(B1, 0, 0, 45, 0.40f, 0.40f, 2, Accent1, LB2),
                    P(B1, 0, 0, 45, 0.28f, 0.28f, 3, Accent2, LB1),
                    P(B1, 0, 0, 45, 0.12f, 0.12f, 4, Highlight, LB1)
                }},
                {"Prism Block", Fractured, Any, {
                    Halo(1.3f), Bas(),
                    P(SL, -0.15f, 0.15f, 45, 1.00f, 0.50f, 0, Accent1, LB2),
                    P(SL, 0.15f, -0.15f, 45, 1.00f, 0.50f, 0, Accent2, LB2),
                    P(SL, 0, 0, 45, 0.90f, 0.05f, 2, Highlight, LB1)
                }},
                {"Rim-Lit Facet Block", Bevel, Any, {
                    Halo(1.3f), Outl(), Fil(0.88f),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 1, Highlight, LB1),
                    P(SL, -0.45f, 0, 90, 1.00f, 0.08f, 1, Accent2, LB1),
                    P(SL, 0.1f, -0.1f, 45, 0.80f, 0.20f, 0, Accent1, LB2)
                }},
                {"Crystal Shard Pair", Cluster, Top, {
                    Halo(1.3f), Fil(1.0f, Fill),
                    P(SP, -0.20f, 0.80f, -12, 0.35f, 1.00f, 0, Accent1, LB2),
                    P(SP, 0.22f, 0.75f, 15, 0.30f, 0.80f, 0, Accent2, LB2),
                    P(SP, -0.18f, 0.82f, -12, 0.08f, 0.90f, 1, Highlight, LB1)
                }},
                {"Magenta Vein Block", Fractured, Any, {
                    Halo(1.3f), Bas(), Fil(0.86f),
                    P(SL, 0, 0, 50, 0.90f, 0.06f, 1, Accent1, LB1),
                    P(SL, 0.1f, 0.1f, -25, 0.50f, 0.05f, 1, Accent1, LB1),
                    P(B1, 0.20f, 0.20f, 45, 0.14f, 0.14f, 2, Highlight, LB1)
                }},
                {"Royal Blue Facet Wall", Panel, Any, {
                    Halo(1.3f), Outl(), Fil(0.88f),
                    P(SL, -0.20f, 0.20f, 45, 0.80f, 0.45f, 0, Accent2, LB2),
                    P(SL, 0.20f, -0.20f, 45, 0.80f, 0.45f, 0, Base, LB2),
                    P(SL, 0, 0, 45, 0.90f, 0.05f, 2, Highlight, LB1)
                }},
                {"Hanging Crystal Stalactite", Hanging, Bottom, {
                    Halo(1.3f), Fil(1.0f, Fill),
                    P(SP, -0.20f, -0.90f, 180, 0.45f, 1.00f, 0, Base, LB2),
                    P(SP, 0.15f, -1.00f, 180, 0.50f, 1.20f, 0, Accent1, LB2),
                    P(SP, 0.35f, -0.75f, 180, 0.30f, 0.70f, -1, Accent2, LB3),
                    P(SP, 0.14f, -1.00f, 180, 0.10f, 1.10f, 1, Highlight, LB1)
                }},
                {"Crystal Floor Bloom", Cluster, Top, {
                    Halo(1.3f), Fil(1.0f, Fill),
                    P(SP, -0.34f, 0.65f, -38, 0.30f, 0.70f, -1, Accent2, LB3),
                    P(SP, -0.12f, 0.80f, -14, 0.32f, 0.95f, 0, Accent1, LB2),
                    P(SP, 0.12f, 0.80f, 14, 0.32f, 0.95f, 0, Base, LB2),
                    P(SP, 0.34f, 0.65f, 38, 0.30f, 0.70f, -1, Accent2, LB3),
                    P(SP, 0, 0.78f, 0, 0.08f, 0.85f, 1, Highlight, LB1)
                }},
            };
            return v;
        }

        // 5. THINKING SPACE II
        inline const std::vector<BlockDesign>& thinkingSpaceII() {
            static const std::vector<BlockDesign> v = {
                {"Void Plate Nebula", Solid, Any, {
                    Halo(1.5f), Outl(), Fil(0.88f),
                    P(B1, -0.15f, 0.10f, 20, 0.50f, 0.40f, 0, Accent1, LB2),
                    P(B1, 0.18f, -0.12f, -15, 0.45f, 0.40f, 0, Accent2, LB2),
                    P(B1, 0.25f, 0.28f, 45, 0.08f, 0.08f, 2, Highlight, LB1)
                }},
                {"Neon Outline Block", Solid, Any, {
                    Halo(1.4f), Outl(), Fil(0.90f),
                    P(B1, 0, 0, 0, 0.66f, 0.66f, 0, Accent1, LB2),
                    P(B1, 0, 0, 0, 0.60f, 0.60f, 1, Fill, LB2)
                }},
                {"Orbit Ring Block", Core, Any, {
                    Halo(1.4f), Outl(), Fil(0.88f),
                    P(B1, 0, 0, 45, 0.72f, 0.72f, 0, Outline, LB2),
                    P(B1, 0, 0, 45, 0.64f, 0.64f, 1, Fill, LB2),
                    P(B1, 0, 0, 45, 0.22f, 0.22f, 2, Accent1, LB1),
                    P(B1, 0.40f, 0.40f, 0, 0.12f, 0.12f, 3, Highlight, LB1)
                }},
                {"Starlight Cross Block", Core, Any, {
                    Halo(1.4f), Outl(), Fil(0.88f),
                    P(SL, 0, 0, 0, 0.85f, 0.08f, 1, Accent1, LB1),
                    P(SL, 0, 0, 90, 0.85f, 0.08f, 1, Accent2, LB1),
                    P(B1, 0, 0, 45, 0.18f, 0.18f, 2, Highlight, LB1)
                }},
                {"Galactic Prism Tile", Fractured, Any, {
                    Halo(1.4f), Bas(),
                    P(SL, -0.14f, 0.14f, 45, 0.95f, 0.42f, 0, Accent1, LB2),
                    P(SL, 0.14f, -0.14f, 45, 0.95f, 0.42f, 0, Detail, LB2),
                    P(SL, 0, 0, 45, 0.90f, 0.05f, 2, Highlight, LB1)
                }},
                {"Cyber Horizon Plate", Panel, Any, {
                    Halo(1.4f), Outl(), Fil(0.86f),
                    P(SL, 0, 0.22f, 0, 0.86f, 0.12f, 1, Accent1, LB1),
                    P(SL, 0, -0.22f, 0, 0.86f, 0.12f, 1, Accent2, LB1),
                    P(B1, 0, 0, 0, 0.24f, 0.24f, 2, Highlight, LB1)
                }},
                {"Cosmic Spire Edge", Cluster, Top, {
                    Halo(1.45f), Outl(), Fil(0.88f),
                    P(SS, -0.26f, 0.62f, 0, 0.36f, 0.55f, -1, Accent2, LB3),
                    P(SS, 0.26f, 0.62f, 0, 0.36f, 0.55f, -1, Accent1, LB3),
                    P(SP, 0, 0.82f, 0, 0.40f, 0.85f, 0, Highlight, LB2)
                }},
                {"Void Lattice Block", Panel, Any, {
                    Halo(1.4f), Outl(), Fil(0.90f),
                    P(SL, -0.25f, 0, 90, 0.86f, 0.06f, 1, Detail, LB2),
                    P(SL, 0.25f, 0, 90, 0.86f, 0.06f, 1, Detail, LB2),
                    P(SL, 0, 0, 0, 0.86f, 0.08f, 2, Accent1, LB1)
                }},
                {"Quasar Core Tile", Core, Any, {
                    Halo(1.55f), Outl(), Fil(0.86f),
                    P(B1, 0, 0, 45, 0.46f, 0.46f, 1, Accent2, LB2),
                    P(B1, 0, 0, 0, 0.30f, 0.30f, 2, Accent1, LB1),
                    P(B1, 0, 0, 45, 0.14f, 0.14f, 3, Highlight, LB1)
                }},
                {"Nebula Edge Frame", Bevel, Any, {
                    Halo(1.4f), Outl(), Fil(0.88f),
                    P(SL, 0, 0.43f, 0, 0.90f, 0.12f, 1, Accent1, LB1),
                    P(SL, 0, -0.43f, 0, 0.90f, 0.12f, 1, Accent2, LB1),
                    P(B1, 0, 0, 45, 0.16f, 0.16f, 2, Highlight, LB1)
                }},
            };
            return v;
        }

        // 6. SNOW / GLACIAL
        inline const std::vector<BlockDesign>& snowGlacial() {
            static const std::vector<BlockDesign> v = {
                {"Frosted Snow Cap", Overhang, Top, {
                    Halo(1.3f), Bas(), Fil(0.86f),
                    P(SL, 0, 0.38f, 0, 1.04f, 0.48f, 1, Accent2, LB1),
                    P(SL, 0, 0.46f, 0, 1.00f, 0.14f, 2, Highlight, LB1),
                    P(B1, -0.32f, 0.12f, 45, 0.20f, 0.24f, 1, Accent2, LB1)
                }},
                {"Hanging Icicle Cluster", Hanging, Bottom, {
                    Halo(1.3f), Bas(), Fil(0.88f),
                    P(SP, -0.28f, -0.78f, 180, 0.32f, 0.78f, -1, Detail, LB3),
                    P(SP, 0.04f, -0.92f, 180, 0.38f, 1.02f, 0, Accent1, LB2),
                    P(SP, 0.30f, -0.72f, 180, 0.28f, 0.68f, -1, Accent2, LB3),
                    P(SP, 0.02f, -0.90f, 180, 0.09f, 0.90f, 1, Highlight, LB1)
                }},
                {"Fractured Glacier Ice", Fractured, Any, {
                    Halo(1.3f), Bas(),
                    P(SL, -0.15f, 0.14f, 28, 0.95f, 0.46f, 0, Detail, LB2),
                    P(SL, 0.16f, -0.14f, -24, 0.95f, 0.46f, 0, Fill, LB2),
                    P(SL, 0, 0, 32, 0.88f, 0.06f, 2, Highlight, LB1)
                }},
                {"Permafrost Core Block", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.86f),
                    P(B1, 0, 0, 45, 0.56f, 0.56f, 1, Detail, LB2),
                    P(B1, 0, 0, 45, 0.34f, 0.34f, 2, Accent1, LB1),
                    P(B1, 0, 0, 45, 0.14f, 0.14f, 3, Highlight, LB1)
                }},
                {"Snowdrift Ledge", Overhang, Top, {
                    Halo(1.3f), Bas(), Fil(0.88f),
                    P(SL, -0.18f, 0.40f, 4, 0.70f, 0.42f, 1, Accent2, LB1),
                    P(SL, 0.20f, 0.38f, -5, 0.66f, 0.40f, 1, Highlight, LB1),
                    P(SL, 0, -0.20f, 0, 0.88f, 0.10f, 2, Detail, LB2)
                }},
                {"Arctic Crystal Spire", Cluster, Top, {
                    Halo(1.3f), Bas(), Fil(0.88f),
                    P(SP, -0.22f, 0.76f, -14, 0.34f, 0.82f, -1, Detail, LB3),
                    P(SP, 0.18f, 0.84f, 12, 0.38f, 0.96f, 0, Accent1, LB2),
                    P(SP, 0.16f, 0.84f, 12, 0.09f, 0.86f, 1, Highlight, LB1)
                }},
                {"Ice Brick Wall", Panel, Any, {
                    Halo(1.25f), Bas(),
                    P(SL, 0, 0, 0, 1.00f, 0.08f, 1, Shadow, LB2),
                    P(SL, 0, 0.25f, 90, 0.50f, 0.08f, 1, Shadow, LB2),
                    P(SL, 0.25f, -0.25f, 90, 0.50f, 0.08f, 1, Shadow, LB2),
                    P(SL, 0, 0.45f, 0, 1.00f, 0.10f, 2, Highlight, LB1)
                }},
                {"Frost Lattice Tile", Panel, Any, {
                    Halo(1.3f), Outl(), Fil(0.88f),
                    P(SL, 0, 0, 45, 0.90f, 0.08f, 1, Detail, LB2),
                    P(SL, 0, 0, -45, 0.90f, 0.08f, 1, Accent1, LB2),
                    P(B1, 0, 0, 0, 0.22f, 0.22f, 2, Highlight, LB1)
                }},
                {"Deep Tundra Block", Solid, Any, {
                    Halo(1.3f), Outl(),
                    P(B1, 0, 0, 0, 0.86f, 0.86f, -2, Shadow, LB2),
                    P(B1, 0.05f, 0.05f, 0, 0.72f, 0.72f, -1, Fill, LB2),
                    P(SL, 0, 0.42f, 0, 0.92f, 0.12f, 1, Accent2, LB1)
                }},
                {"Snowflake Emblem Block", Core, Any, {
                    Halo(1.35f), Outl(), Fil(0.86f),
                    P(SL, 0, 0, 0, 0.78f, 0.08f, 1, Highlight, LB1),
                    P(SL, 0, 0, 90, 0.78f, 0.08f, 1, Highlight, LB1),
                    P(SL, 0, 0, 45, 0.68f, 0.06f, 1, Accent1, LB1),
                    P(SL, 0, 0, -45, 0.68f, 0.06f, 1, Accent1, LB1)
                }},
            };
            return v;
        }

    } // namespace lib

    inline std::span<const BlockDesign> designsFor(StyleId id) {
        switch (id) {
            case StyleId::Artemis13:        return lib::artemis13();
            case StyleId::Penumbral:        return lib::penumbral();
            case StyleId::Acheron:          return lib::acheron();
            case StyleId::Amethyst:         return lib::amethyst();
            case StyleId::ThinkingSpaceII:  return lib::thinkingSpaceII();
            case StyleId::SnowGlacial:      return lib::snowGlacial();
            default:                        return {};
        }
    }

    inline std::string validateLibrary() {
        for (int i = 0; i < kStyleCount; ++i) {
            auto id = static_cast<StyleId>(i);
            auto designs = designsFor(id);
            if (designs.size() < 10) {
                return std::string(getPreset(id).displayName) + ": fewer than 10 designs";
            }
            for (auto const& d : designs) {
                if (d.parts.size() < 4 || d.parts.size() > 7) {
                    return std::string(getPreset(id).displayName) + " / " + d.name + ": part count must be 4..7";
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
