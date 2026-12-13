#include "StyleEngine.hpp"
#include "BlockLibrary.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

namespace adm {

    namespace {

        constexpr float kGridSize = 30.f;
        constexpr float kPlayerSpeed1x = 311.58f;

        struct CellCoord {
            int gx;
            int gy;
            bool operator==(CellCoord const& o) const { return gx == o.gx && gy == o.gy; }
        };

        struct CellHash {
            size_t operator()(CellCoord const& c) const {
                return (static_cast<size_t>(c.gx) * 73856093u) ^ (static_cast<size_t>(c.gy) * 19349663u);
            }
        };

        bool isSolidLayoutBlock(int id) {
            switch (id) {
                case 1: case 2: case 3: case 4: case 5: case 6: case 7:
                case 40: case 83: case 211: case 467: case 468: case 469: case 470:
                case 915: case 997:
                    return true;
                default:
                    return (id >= 1 && id <= 7) || (id >= 467 && id <= 472);
            }
        }

        bool isSpikeObject(int id) {
            return id == 8 || id == 9 || id == 39 || id == 103 || id == 144 || id == 145 || id == 205;
        }

        void applyColorAction(GJEffectManager* em, int channelId, ColorDef const& def) {
            if (!em) return;
            if (auto* action = em->getColorAction(channelId)) {
                action->m_fromColor = ccc3(def.r, def.g, def.b);
                action->m_toColor = ccc3(def.r, def.g, def.b);
                action->m_fromOpacity = def.opacity;
                action->m_toOpacity = def.opacity;
                action->m_blending = def.blending;
            }
        }

        void configurePalette(LevelEditorLayer* editor, StylePreset const& preset, bool applyColors, bool applyAtmosphere) {
            auto* em = editor->m_levelSettings ? editor->m_levelSettings->m_effectManager : nullptr;
            if (!em) return;

            if (applyColors) {
                for (int i = 0; i < kSlotCount; ++i) {
                    auto slot = static_cast<Slot>(i);
                    applyColorAction(em, channelFor(slot), preset.color(slot));
                }
            }

            if (applyAtmosphere) {
                applyColorAction(em, 1000, preset.atmosphere.bg);
                applyColorAction(em, 1001, preset.atmosphere.ground);
                applyColorAction(em, 1009, preset.atmosphere.ground2);
                applyColorAction(em, 1002, preset.atmosphere.line);
            }
        }

        void appendObjectString(
            std::string& out,
            int objId,
            float x,
            float y,
            float rot,
            float scaleX,
            float scaleY,
            int zOrder,
            int zLayer,
            int mainCol,
            int detailCol,
            bool noTouch,
            bool flipX = false,
            bool flipY = false
        ) {
            if (!out.empty()) out += ';';
            out += fmt::format(
                "1,{},2,{:.2f},3,{:.2f},6,{:.2f},21,{},24,{},25,{},128,{:.3f},129,{:.3f}",
                objId, x, y, rot, mainCol, zLayer, zOrder, scaleX, scaleY
            );
            if (detailCol > 0) {
                out += fmt::format(",22,{}", detailCol);
            }
            if (flipX) out += ",4,1";
            if (flipY) out += ",5,1";
            if (noTouch) out += ",121,1";
        }

        void appendPulseTrigger(
            std::string& out,
            float x,
            float y,
            int targetChannel,
            ColorDef const& pulseCol,
            float fadeIn,
            float hold,
            float fadeOut
        ) {
            if (!out.empty()) out += ';';
            out += fmt::format(
                "1,1006,2,{:.2f},3,{:.2f},7,{},8,{},9,{},45,{:.3f},46,{:.3f},47,{:.3f},51,{},52,0",
                x, y, pulseCol.r, pulseCol.g, pulseCol.b, fadeIn, hold, fadeOut, targetChannel
            );
        }

    } // namespace

    ApplyResult StyleEngine::applyStyle(LevelEditorLayer* editor, DecoOptions const& options) {
        if (!editor || !editor->m_objects) {
            return {false, 0, "Level editor objects could not be accessed."};
        }

        auto* mod = Mod::get();
        float density = std::clamp(mod->getSettingValue<float>("decoration-density"), 0.1f, 1.0f);
        int userSeed = mod->getSettingValue<int>("random-seed");
        bool applyColors = mod->getSettingValue<bool>("apply-colors");
        bool applyAtmosphere = mod->getSettingValue<bool>("apply-atmosphere");
        bool noTouch = mod->getSettingValue<bool>("no-touch-decor");

        std::mt19937 rng(userSeed == 0 ? std::random_device{}() : static_cast<uint32_t>(userSeed));
        std::uniform_real_distribution<float> unitDist(0.f, 1.f);

        auto const& preset = getPreset(options.style);
        auto designs = designsFor(options.style);
        if (designs.empty()) {
            return {false, 0, "No block designs found for the selected style."};
        }

        std::unordered_set<CellCoord, CellHash> solidGrid;
        std::unordered_set<CellCoord, CellHash> safeZoneGrid;
        std::vector<GameObject*> solidBlocks;
        std::vector<GameObject*> spikes;

        float minX = 1e9f, maxX = -1e9f;
        float minY = 1e9f, maxY = -1e9f;
        bool hasAnyObject = false;

        for (auto* obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            if (!obj) continue;
            auto pos = obj->getPosition();
            int id = obj->m_objectID;

            hasAnyObject = true;
            minX = std::min(minX, pos.x);
            maxX = std::max(maxX, pos.x);
            minY = std::min(minY, pos.y);
            maxY = std::max(maxY, pos.y);

            int gx = static_cast<int>(std::round((pos.x - 15.f) / kGridSize));
            int gy = static_cast<int>(std::round((pos.y - 15.f) / kGridSize));

            for (int dx = -2; dx <= 2; ++dx) {
                for (int dy = -2; dy <= 2; ++dy) {
                    safeZoneGrid.insert({gx + dx, gy + dy});
                }
            }

            if (isSolidLayoutBlock(id)) {
                solidGrid.insert({gx, gy});
                solidBlocks.push_back(obj);
            } else if (isSpikeObject(id)) {
                spikes.push_back(obj);
            }
        }

        if (!hasAnyObject || (solidBlocks.empty() && spikes.empty())) {
            return {false, 0, "Place some blocks or spikes in your layout first!"};
        }

        configurePalette(editor, preset, applyColors, applyAtmosphere);

        std::string batchString;
        batchString.reserve(65536);

        std::vector<const BlockDesign*> topDesigns, bottomDesigns, anyDesigns;
        for (auto const& d : designs) {
            if (d.exposure == Exposure::Top) topDesigns.push_back(&d);
            else if (d.exposure == Exposure::Bottom) bottomDesigns.push_back(&d);
            else anyDesigns.push_back(&d);
        }
        if (anyDesigns.empty()) {
            for (auto const& d : designs) anyDesigns.push_back(&d);
        }

        std::unordered_map<CellCoord, size_t, CellHash> chosenDesignIndex;

        for (size_t i = 0; i < solidBlocks.size(); ++i) {
            if (unitDist(rng) > density) continue;

            auto* block = solidBlocks.at(i);
            auto pos = block->getPosition();
            int gx = static_cast<int>(std::round((pos.x - 15.f) / kGridSize));
            int gy = static_cast<int>(std::round((pos.y - 15.f) / kGridSize));

            bool expTop = !solidGrid.contains({gx, gy + 1});
            bool expBottom = !solidGrid.contains({gx, gy - 1});
            bool expLeft = !solidGrid.contains({gx - 1, gy});
            bool expRight = !solidGrid.contains({gx + 1, gy});

            const std::vector<const BlockDesign*>* pool = &anyDesigns;
            if (expTop && !topDesigns.empty() && unitDist(rng) < 0.65f) {
                pool = &topDesigns;
            } else if (expBottom && !bottomDesigns.empty() && unitDist(rng) < 0.65f) {
                pool = &bottomDesigns;
            }

            size_t pick = 0;
            if (options.blockVariety && pool->size() > 1) {
                std::uniform_int_distribution<size_t> dist(0, pool->size() - 1);
                pick = dist(rng);
                if (auto it = chosenDesignIndex.find({gx - 1, gy}); it != chosenDesignIndex.end() && it->second == pick) {
                    pick = (pick + 1) % pool->size();
                }
            }
            chosenDesignIndex[{gx, gy}] = pick;

            auto const& design = *pool->at(pick);
            for (auto const& part : design.parts) {
                float sx = part.scaleX;
                float sy = part.scaleY;
                if (part.color == Slot::Glow) {
                    sx *= preset.atmosphere.glowScale;
                    sy *= preset.atmosphere.glowScale;
                }

                int mainCol = channelFor(part.color);
                int detailCol = (part.detail != Slot::Count) ? channelFor(part.detail) : 0;

                appendObjectString(
                    batchString,
                    part.objectId,
                    pos.x + part.x * kGridSize,
                    pos.y + part.y * kGridSize,
                    part.rotation,
                    sx,
                    sy,
                    part.zOrder,
                    part.zLayer,
                    mainCol,
                    detailCol,
                    noTouch,
                    (part.flags & FlagFlipX) != 0,
                    (part.flags & FlagFlipY) != 0
                );
            }

            float rimThick = 0.08f * preset.atmosphere.outlineThickness;
            int outCol = channelFor(Slot::Outline);
            if (expTop) {
                appendObjectString(batchString, Obj::Slab, pos.x, pos.y + 13.8f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            }
            if (expBottom) {
                appendObjectString(batchString, Obj::Slab, pos.x, pos.y - 13.8f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            }
            if (expLeft) {
                appendObjectString(batchString, Obj::Slab, pos.x - 13.8f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            }
            if (expRight) {
                appendObjectString(batchString, Obj::Slab, pos.x + 13.8f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            }
        }

        for (auto* spike : spikes) {
            auto pos = spike->getPosition();
            float rot = spike->getRotation();
            int id = spike->m_objectID;

            appendObjectString(batchString, id, pos.x, pos.y, rot, 1.18f * preset.atmosphere.glowScale, 1.18f * preset.atmosphere.glowScale, -4, LB3, channelFor(Slot::Glow), 0, noTouch);
            appendObjectString(batchString, id, pos.x, pos.y, rot, 0.72f, 0.72f, 2, LB1, channelFor(Slot::Accent1), 0, noTouch);
            appendObjectString(batchString, id, pos.x, pos.y, rot, 0.36f, 0.36f, 4, LB1, channelFor(Slot::Highlight), 0, noTouch);
        }

        if (options.semiBackgrounds) {
            float spanStart = std::max(0.f, minX - 120.f);
            float spanEnd = maxX + 240.f;
            float midY = (minY + maxY) * 0.5f;

            std::uniform_real_distribution<float> stepDist(150.f, 260.f);
            std::uniform_real_distribution<float> heightScale(3.5f, 7.5f);
            std::uniform_real_distribution<float> widthScale(1.2f, 2.8f);
            std::uniform_real_distribution<float> tiltDist(-14.f, 14.f);

            for (float x = spanStart; x <= spanEnd; x += stepDist(rng)) {
                float h = heightScale(rng);
                float w = widthScale(rng);
                float rot = (options.style == StyleId::Amethyst || options.style == StyleId::SnowGlacial)
                    ? tiltDist(rng) : 0.f;

                appendObjectString(batchString, Obj::Block1, x, midY + 40.f, rot, w * 1.4f, h * 1.3f, -15, LB4, channelFor(Slot::Shadow), 0, true);
                appendObjectString(batchString, Obj::Block1, x + 55.f, midY - 20.f, -rot * 0.6f, w, h, -10, LB3, channelFor(Slot::Detail), 0, true);

                if (options.style == StyleId::Amethyst || options.style == StyleId::SnowGlacial) {
                    appendObjectString(batchString, Obj::Spike, x + 55.f, midY - 20.f + (h * 15.f), -rot * 0.6f, w, 2.2f, -9, LB3, channelFor(Slot::Accent2), 0, true);
                }
            }
        }

        if (options.safeZoneAirDeco) {
            int minGX = static_cast<int>(std::floor(minX / kGridSize)) - 2;
            int maxGX = static_cast<int>(std::ceil(maxX / kGridSize)) + 6;
            int minGY = std::max(1, static_cast<int>(std::floor(minY / kGridSize)) - 4);
            int maxGY = static_cast<int>(std::ceil(maxY / kGridSize)) + 6;

            std::uniform_real_distribution<float> rotDist(0.f, 360.f);
            std::uniform_real_distribution<float> sizeDist(0.14f, 0.34f);

            for (int gx = minGX; gx <= maxGX; gx += 3) {
                for (int gy = minGY; gy <= maxGY; gy += 3) {
                    if (safeZoneGrid.contains({gx, gy})) continue;
                    if (unitDist(rng) > 0.28f) continue;

                    float wx = gx * kGridSize + 15.f;
                    float wy = gy * kGridSize + 15.f;
                    float s = sizeDist(rng);
                    float r = rotDist(rng);

                    int airObj = (options.style == StyleId::Amethyst || options.style == StyleId::SnowGlacial)
                        ? Obj::SpikeSmall : Obj::Block1;
                    Slot airSlot = (unitDist(rng) < 0.5f) ? Slot::Highlight : Slot::Accent1;

                    appendObjectString(batchString, airObj, wx, wy, r, s, s, -5, LB3, channelFor(airSlot), 0, true);
                    appendObjectString(batchString, Obj::Block1, wx, wy, 45.f, s * 2.4f, s * 2.4f, -6, LB4, channelFor(Slot::Glow), 0, true);
                }
            }
        }

        if (options.cameraVignette) {
            float spanStart = std::max(0.f, minX - 180.f);
            float spanEnd = maxX + 360.f;
            float topY = maxY + 180.f;
            float botY = std::max(15.f, minY - 120.f);

            for (float x = spanStart; x <= spanEnd; x += 180.f) {
                appendObjectString(batchString, Obj::Block1, x, topY, 0.f, 6.5f, 3.0f, 15, LT1, channelFor(Slot::Shadow), 0, true);
                appendObjectString(batchString, Obj::Block1, x, botY, 0.f, 6.5f, 2.5f, 15, LT1, channelFor(Slot::Shadow), 0, true);
            }
        }

        if (options.beatPulses && options.bpm > 0.0) {
            double beatIntervalSec = 60.0 / options.bpm;
            float beatSpacingUnits = static_cast<float>(beatIntervalSec * kPlayerSpeed1x);
            float startX = static_cast<float>(options.startOffsetSec * kPlayerSpeed1x);
            float endX = maxX + 300.f;
            float triggerY = maxY + 260.f;

            auto const& glowPulseCol = preset.color(Slot::Highlight);
            auto const& bgPulseCol = preset.color(Slot::Accent1);

            int beatIndex = 0;
            for (float x = startX; x <= endX; x += beatSpacingUnits, ++beatIndex) {
                if (x < 0.f) continue;
                appendPulseTrigger(batchString, x, triggerY, channelFor(Slot::Glow), glowPulseCol, 0.02f, 0.04f, 0.22f);
                if (beatIndex % 4 == 0) {
                    ColorDef subtleBg{
                        static_cast<uint8_t>(std::min(255, preset.atmosphere.bg.r + bgPulseCol.r / 5)),
                        static_cast<uint8_t>(std::min(255, preset.atmosphere.bg.g + bgPulseCol.g / 5)),
                        static_cast<uint8_t>(std::min(255, preset.atmosphere.bg.b + bgPulseCol.b / 5)),
                        1.f, false
                    };
                    appendPulseTrigger(batchString, x, triggerY + 30.f, 1000, subtleBg, 0.03f, 0.05f, 0.30f);
                }
            }
        }

        if (batchString.empty()) {
            return {false, 0, "No decoration objects were generated."};
        }

        auto* created = editor->createObjectsFromString(batchString, true, true);
        int count = created ? static_cast<int>(created->count()) : 0;

        if (created && count > 0) {
         if (auto* undoObj = UndoObject::createWithArray(created, UndoCommand::New)) {
             if (editor->m_undoObjects) {
                 editor->m_undoObjects->addObject(undoObj);
             }
         }
         if (editor->m_editorUI) {
             editor->m_editorUI->updateButtons();
         }
     }

        return {true, count, fmt::format("{}: decorated with {} objects!", preset.displayName, count)};
    }

} // namespace adm
