#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace adm {

    enum class StyleId : int {
        Artemis13 = 0,
        Penumbral,
        Acheron,
        Amethyst,
        ThinkingSpaceII,
        SnowGlacial,
        Count
    };
    inline constexpr int kStyleCount = static_cast<int>(StyleId::Count);

    enum class Slot : uint8_t {
        Background = 0,
        Base,
        Fill,
        Outline,
        Glow,
        Accent1,
        Accent2,
        Highlight,
        Shadow,
        Detail,
        Count
    };
    inline constexpr int kSlotCount = static_cast<int>(Slot::Count);

    inline constexpr int kFirstChannel = 201;

    constexpr int channelFor(Slot slot) {
        return kFirstChannel + static_cast<int>(slot);
    }

    struct ColorDef {
        uint8_t r, g, b;
        float opacity;
        bool blending;
    };

    constexpr ColorDef C(uint8_t r, uint8_t g, uint8_t b, float opacity = 1.f, bool blending = false) {
        return ColorDef{r, g, b, opacity, blending};
    }

    struct Atmosphere {
        ColorDef bg;             // channel 1000
        ColorDef ground;         // channel 1001
        ColorDef ground2;        // channel 1009
        ColorDef line;           // channel 1002
        bool lineBlending;
        int bgId;
        int groundId;
        float glowScale;
        float glowOpacity;
        float outlineThickness;
        float vignette;
        const char* particleHint;
        const char* mood;
    };

    struct StylePreset {
        StyleId id;
        const char* key;
        const char* displayName;
        const char* description;
        std::array<ColorDef, kSlotCount> palette;
        Atmosphere atmosphere;

        constexpr const ColorDef& color(Slot s) const {
            return palette[static_cast<size_t>(s)];
        }
    };

    inline constexpr std::array<StylePreset, kStyleCount> kPresets = {{

        // 1. ARTEMIS 13
        StylePreset{
            StyleId::Artemis13,
            "artemis13",
            "Artemis 13",
            "High-contrast black-and-white glow with glossy dark fills, sharp white outlines and electric blue/purple accents.",
            {{
                C(0, 0, 0),
                C(24, 24, 30),
                C(8, 8, 11),
                C(255, 255, 255),
                C(255, 255, 255, 0.55f, true),
                C(70, 120, 255, 0.95f, true),
                C(150, 80, 255, 0.90f, true),
                C(255, 255, 255, 0.90f, true),
                C(0, 0, 0),
                C(46, 46, 60, 0.85f)
            }},
            Atmosphere{
                .bg = C(0, 0, 0),
                .ground = C(6, 6, 8),
                .ground2 = C(14, 14, 20),
                .line = C(255, 255, 255, 1.f, true),
                .lineBlending = true,
                .bgId = 1,
                .groundId = 1,
                .glowScale = 1.0f,
                .glowOpacity = 0.55f,
                .outlineThickness = 1.0f,
                .vignette = 0.35f,
                .particleHint = "white dust, sparse electric blue sparks",
                .mood = "clean, stark, cinematic"
            }
        },

        // 2. PENUMBRAL
        StylePreset{
            StyleId::Penumbral,
            "penumbral",
            "Penumbral",
            "Monochromatic shaded grey and charcoal with industrial bevels and glowing orange accent highlights.",
            {{
                C(18, 18, 21),
                C(92, 92, 98),
                C(52, 52, 58),
                C(156, 156, 162),
                C(255, 140, 30, 0.50f, true),
                C(255, 128, 20, 0.95f, true),
                C(255, 192, 84, 0.90f, true),
                C(214, 214, 220),
                C(22, 22, 26),
                C(34, 34, 38)
            }},
            Atmosphere{
                .bg = C(20, 20, 23),
                .ground = C(30, 30, 34),
                .ground2 = C(44, 44, 50),
                .line = C(255, 140, 30, 1.f, true),
                .lineBlending = true,
                .bgId = 4,
                .groundId = 2,
                .glowScale = 0.8f,
                .glowOpacity = 0.50f,
                .outlineThickness = 1.0f,
                .vignette = 0.45f,
                .particleHint = "slow orange embers, faint grey dust",
                .mood = "industrial, shaded, heavy"
            }
        },

        // 3. ACHERON
        StylePreset{
            StyleId::Acheron,
            "acheron",
            "Acheron",
            "Dark 1.9-styled greyscale and crimson Hell atmosphere with pitch-black bricks, heavy dark outer glow and blood-red accents.",
            {{
                C(10, 0, 0),
                C(34, 34, 36),
                C(12, 12, 14),
                C(64, 64, 68),
                C(0, 0, 0, 0.80f, false),
                C(210, 0, 0, 0.95f, true),
                C(120, 0, 12, 0.90f),
                C(255, 70, 56, 0.90f, true),
                C(0, 0, 0),
                C(72, 0, 0, 0.85f)
            }},
            Atmosphere{
                .bg = C(14, 0, 0),
                .ground = C(8, 8, 9),
                .ground2 = C(26, 4, 4),
                .line = C(210, 0, 0, 1.f, true),
                .lineBlending = true,
                .bgId = 13,
                .groundId = 3,
                .glowScale = 1.5f,
                .glowOpacity = 0.80f,
                .outlineThickness = 0.8f,
                .vignette = 0.70f,
                .particleHint = "falling ash, rising red embers",
                .mood = "oppressive, hellish, 1.9 nostalgia"
            }
        },

        // 4. AMETHYST
        StylePreset{
            StyleId::Amethyst,
            "amethyst",
            "Amethyst",
            "Crystal cave with deep violet/indigo shadows, faceted purple, magenta and royal-blue crystal layers and bright specular rims.",
            {{
                C(14, 4, 34),
                C(76, 32, 150),
                C(38, 14, 92),
                C(192, 124, 255),
                C(150, 60, 255, 0.55f, true),
                C(214, 52, 226, 0.90f, true),
                C(66, 108, 232, 0.90f, true),
                C(246, 228, 255, 0.95f, true),
                C(10, 3, 36),
                C(104, 52, 196, 0.90f)
            }},
            Atmosphere{
                .bg = C(16, 6, 38),
                .ground = C(22, 8, 52),
                .ground2 = C(46, 20, 108),
                .line = C(192, 124, 255, 1.f, true),
                .lineBlending = true,
                .bgId = 7,
                .groundId = 4,
                .glowScale = 1.1f,
                .glowOpacity = 0.55f,
                .outlineThickness = 1.0f,
                .vignette = 0.40f,
                .particleHint = "floating crystal motes, violet sparkles",
                .mood = "mystic cave, shimmering"
            }
        },

        // 5. THINKING SPACE II
        StylePreset{
            StyleId::ThinkingSpaceII,
            "thinking_space_ii",
            "Thinking Space II",
            "Cosmic space glow with a deep void backdrop, neon cyan/magenta/violet nebula layers and sleek futuristic outlines.",
            {{
                C(3, 0, 16),
                C(22, 10, 54),
                C(9, 4, 30),
                C(0, 236, 255),
                C(0, 220, 255, 0.60f, true),
                C(255, 0, 204, 0.85f, true),
                C(150, 60, 255, 0.85f, true),
                C(206, 255, 255, 0.95f, true),
                C(2, 0, 10),
                C(62, 30, 142, 0.85f)
            }},
            Atmosphere{
                .bg = C(3, 0, 16),
                .ground = C(6, 2, 24),
                .ground2 = C(20, 8, 58),
                .line = C(0, 236, 255, 1.f, true),
                .lineBlending = true,
                .bgId = 19,
                .groundId = 19,
                .glowScale = 1.25f,
                .glowOpacity = 0.60f,
                .outlineThickness = 1.0f,
                .vignette = 0.55f,
                .particleHint = "twinkling stars, cyan/magenta nebula motes",
                .mood = "cosmic, futuristic, vibrant"
            }
        },

        // 6. SNOW / GLACIAL
        StylePreset{
            StyleId::SnowGlacial,
            "snow_glacial",
            "Snow / Glacial",
            "Crisp winter and ice cavern aesthetic with arctic navy shadows, frosted snow caps, translucent cyan ice facets and frosty glow.",
            {{
                C(14, 28, 48),
                C(75, 145, 195),
                C(28, 62, 96),
                C(245, 252, 255),
                C(140, 225, 255, 0.50f, true),
                C(110, 230, 255, 0.95f, true),
                C(245, 250, 255, 0.95f, false),
                C(255, 255, 255, 0.98f, true),
                C(10, 22, 40),
                C(135, 200, 235, 0.85f)
            }},
            Atmosphere{
                .bg = C(14, 28, 48),
                .ground = C(12, 24, 42),
                .ground2 = C(24, 48, 78),
                .line = C(210, 245, 255, 1.f, true),
                .lineBlending = true,
                .bgId = 12,
                .groundId = 12,
                .glowScale = 1.10f,
                .glowOpacity = 0.50f,
                .outlineThickness = 1.0f,
                .vignette = 0.45f,
                .particleHint = "drifting snowflakes, frost sparkles",
                .mood = "crisp, glacial, serene"
            }
        }
    }};

    inline const StylePreset& getPreset(StyleId id) {
        int idx = static_cast<int>(id);
        if (idx < 0 || idx >= kStyleCount) idx = 0;
        return kPresets[static_cast<size_t>(idx)];
    }

    inline const StylePreset* findPresetByName(std::string_view name) {
        for (const auto& p : kPresets) {
            if (name == p.displayName || name == p.key) {
                return &p;
            }
        }
        return nullptr;
    }

} // namespace adm
