#include "StyleEngine.hpp"
#include "BlockLibrary.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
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

        bool isSawObject(int id) {
            switch (id) {
                case 88: case 89: case 98:
                case 183: case 184: case 185:
                case 397: case 398: case 399:
                case 678: case 679: case 680:
                case 740: case 741: case 742:
                case 1619: case 1620:
                case 1705: case 1706: case 1707:
                    return true;
                default:
                    return false;
            }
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

        void appendPart(
            std::string& out, int objId,
            float x, float y, float rot, float scaleX, float scaleY,
            int zOrder, int zLayer, int mainCol, int detailCol,
            bool noTouch, bool flipX = false, bool flipY = false
        ) {
            if (!out.empty()) out += ';';
            out += fmt::format(
                "1,{},2,{:.2f},3,{:.2f},6,{:.2f},21,{},24,{},25,{},128,{:.3f},129,{:.3f}",
                objId, x, y, rot, mainCol, zLayer, zOrder, scaleX, scaleY
            );
            if (detailCol > 0) out += fmt::format(",22,{}", detailCol);
            if (flipX) out += ",4,1";
            if (flipY) out += ",5,1";
            if (noTouch) out += ",121,1";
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
        std::vector<GameObject*> saws;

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

            for (int dx = -3; dx <= 3; ++dx) {
                for (int dy = -3; dy <= 3; ++dy) {
                    safeZoneGrid.insert({gx + dx, gy + dy});
                }
            }

            if (isSolidLayoutBlock(id)) {
                solidGrid.insert({gx, gy});
                solidBlocks.push_back(obj);
            } else if (isSpikeObject(id)) {
                spikes.push_back(obj);
            } else if (isSawObject(id)) {
                saws.push_back(obj);
            }
        }

        if (!hasAnyObject || (solidBlocks.empty() && spikes.empty() && saws.empty())) {
            return {false, 0, "Place some blocks, spikes, or saws in your layout first!"};
        }

        configurePalette(editor, preset, applyColors, applyAtmosphere);

        std::string batch;
        batch.reserve(65536);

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
            auto* block = solidBlocks.at(i);
            auto pos = block->getPosition();
            int gx = static_cast<int>(std::round((pos.x - 15.f) / kGridSize));
            int gy = static_cast<int>(std::round((pos.y - 15.f) / kGridSize));

            bool expTop = !solidGrid.contains({gx, gy + 1});
            bool expBottom = !solidGrid.contains({gx, gy - 1});
            bool expLeft = !solidGrid.contains({gx - 1, gy});
            bool expRight = !solidGrid.contains({gx + 1, gy});

            appendPart(batch, Obj::SolidBlock, pos.x, pos.y, 0.f, 1.0f, 1.0f, -4, LB3, channelFor(Slot::Base), 0, false);

            if (unitDist(rng) <= density) {
                const std::vector<const BlockDesign*>* pool = &anyDesigns;
                if (expTop && !topDesigns.empty()) {
                    pool = &topDesigns;
                } else if (expBottom && !bottomDesigns.empty() && unitDist(rng) < 0.70f) {
                    pool = &bottomDesigns;
                }

                size_t pick = 0;
                if (options.blockVariety && pool->size() > 1) {
                    pick = static_cast<size_t>((std::abs(gx / 2) + std::abs(gy)) % pool->size());
                    if (auto it = chosenDesignIndex.find({gx - 2, gy}); it != chosenDesignIndex.end() && it->second == pick) {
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

                    appendPart(
                        batch, part.objectId,
                        pos.x + part.x * kGridSize, pos.y + part.y * kGridSize,
                        part.rotation, sx, sy, part.zOrder, part.zLayer,
                        mainCol, detailCol, noTouch,
                        (part.flags & FlagFlipX) != 0, (part.flags & FlagFlipY) != 0
                    );
                }
            }

            float rimThick = 0.08f * preset.atmosphere.outlineThickness;
            int outCol = channelFor(Slot::Outline);
            if (expTop) appendPart(batch, Obj::RimLine, pos.x, pos.y + 14.0f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            if (expBottom) appendPart(batch, Obj::RimLine, pos.x, pos.y - 14.0f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            if (expLeft) appendPart(batch, Obj::RimLine, pos.x - 14.0f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            if (expRight) appendPart(batch, Obj::RimLine, pos.x + 14.0f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
        }

        for (auto* spike : spikes) {
            auto pos = spike->getPosition();
            float rot = spike->getRotation();
            float sx = std::abs(spike->getScaleX());
            float sy = std::abs(spike->getScaleY());
            int id = spike->m_objectID;

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, rot, 0.85f * sx * preset.atmosphere.glowScale, 0.85f * sy * preset.atmosphere.glowScale, -4, LB3, channelFor(Slot::Glow), 0, true);
            appendPart(batch, id, pos.x, pos.y, rot, sx, sy, 2, LB1, channelFor(Slot::Outline), 0, false);
            appendPart(batch, id, pos.x, pos.y, rot, 0.68f * sx, 0.68f * sy, 4, LB1, channelFor(Slot::Accent1), 0, true);
            appendPart(batch, id, pos.x, pos.y, rot, 0.34f * sx, 0.34f * sy, 6, LB1, channelFor(Slot::Highlight), 0, true);
        }

        for (auto* saw : saws) {
            auto pos = saw->getPosition();
            float rot = saw->getRotation();
            float sx = std::abs(saw->getScaleX());
            float sy = std::abs(saw->getScaleY());
            int id = saw->m_objectID;

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, 0.f, 1.45f * sx * preset.atmosphere.glowScale, 1.45f * sy * preset.atmosphere.glowScale, -5, LB3, channelFor(Slot::Glow), 0, true);
            appendPart(batch, id, pos.x, pos.y, rot, sx, sy, 1, LB1, channelFor(Slot::Outline), 0, false);
            appendPart(batch, id, pos.x, pos.y, rot + 22.5f, 0.72f * sx, 0.72f * sy, 3, LB1, channelFor(Slot::Accent1), 0, true);
            appendPart(batch, Obj::StarCross, pos.x, pos.y, 0.f, 0.46f * sx, 0.46f * sy, 6, LB1, channelFor(Slot::Highlight), 0, true);
        }


        // 3-Layer Parallax Background Silhouettes (Distant Peaks & Glowing Ridges)
        if (options.semiBackgrounds) {
            float spanStart = std::max(0.f, minX - 90.f);
            float spanEnd = maxX + 180.f;
            float baseGroundY = std::max(45.f, minY - 30.f);

            std::uniform_real_distribution<float> stepDist(150.f, 230.f);
            std::uniform_real_distribution<float> spireH(3.2f, 6.0f);
            std::uniform_real_distribution<float> spireW(0.45f, 0.85f);

            for (float x = spanStart; x <= spanEnd; x += stepDist(rng)) {
                float h = spireH(rng);
                float w = spireW(rng);

                // Layer 1 (B4): Tall shadow peak
                appendPart(batch, Obj::LineBeam, x, baseGroundY + (h * 15.f), 90.f, h * 1.25f, w * 1.6f, -18, LB4, channelFor(Slot::Shadow), 0, true);
                // Layer 2 (B3): Mid-tone glacier/crystal body
                appendPart(batch, Obj::LineBeam, x + 42.f, baseGroundY + (h * 12.f), 90.f, h, w * 1.15f, -14, LB3, channelFor(Slot::Detail), 0, true);
                // Layer 3 (B3): Bright rim highlight & soft atmospheric glow
                appendPart(batch, Obj::LineBeam, x + 38.f, baseGroundY + (h * 12.f), 90.f, h * 0.96f, 0.14f, -12, LB3, channelFor(Slot::Accent1), 0, true);
                appendPart(batch, Obj::GlowOrb, x + 42.f, baseGroundY + (h * 14.f), 0.f, 1.8f, 1.8f, -19, LB4, channelFor(Slot::Glow), 0, true);
            }
        }

        // Rich Multi-Object Air Deco Clusters (Snowflakes, Crystal Shards & Nebula Motes)
        if (options.safeZoneAirDeco) {
            int minGX = static_cast<int>(std::floor(minX / kGridSize));
            int maxGX = static_cast<int>(std::ceil(maxX / kGridSize)) + 2;
            int minGY = std::max(2, static_cast<int>(std::floor(minY / kGridSize)) - 2);
            int maxGY = static_cast<int>(std::ceil(maxY / kGridSize)) + 5;

            std::uniform_real_distribution<float> rotDist(0.f, 90.f);
            std::uniform_real_distribution<float> sizeDist(0.24f, 0.42f);

            for (int gx = minGX; gx <= maxGX; gx += 4) {
                for (int gy = minGY; gy <= maxGY; gy += 4) {
                    if (safeZoneGrid.contains({gx, gy})) continue;
                    if (unitDist(rng) > 0.36f) continue;

                    float wx = gx * kGridSize + 15.f;
                    float wy = gy * kGridSize + 15.f;
                    float s = sizeDist(rng);
                    float r = rotDist(rng);

                    // 1. Wide soft glow aura
                    appendPart(batch, Obj::GlowOrb, wx, wy, 0.f, s * 2.6f, s * 2.6f, -8, LB4, channelFor(Slot::Glow), 0, true);
                    // 2. Angled beveled crystal / ice core
                    appendPart(batch, Obj::BevelBlock, wx, wy, r, s * 0.85f, s * 0.85f, -6, LB3, channelFor(Slot::Detail), 0, true);
                    // 3. Dual-layered snowflake / star cross flare
                    appendPart(batch, Obj::StarCross, wx, wy, r, s * 1.15f, s * 1.15f, -4, LB3, channelFor(Slot::Accent1), 0, true);
                    appendPart(batch, Obj::StarCross, wx, wy, r + 45.f, s * 0.75f, s * 0.75f, -3, LB3, channelFor(Slot::Highlight), 0, true);

                    if (options.style == StyleId::SnowGlacial || options.style == StyleId::ThinkingSpaceII) {
                        // Drifting snow mist / nebula cloud puff
                        appendPart(batch, Obj::CloudPuff, wx + 8.f, wy - 6.f, 0.f, s * 1.3f, s * 0.75f, -7, LB4, channelFor(Slot::Accent2), 0, true);
                    }
                }
            }
        }

        // Beat-Synced Pulse Triggers (ID 1006)
        if (options.beatPulses && options.bpm > 0.0) {
            double beatIntervalSec = 60.0 / options.bpm;
            float beatSpacingUnits = static_cast<float>(beatIntervalSec * kPlayerSpeed1x);
            float startX = static_cast<float>(options.startOffsetSec * kPlayerSpeed1x);
            float endX = maxX + 240.f;
            float triggerY = maxY + 220.f;

            auto const& glowPulseCol = preset.color(Slot::Highlight);
            auto const& bgPulseCol = preset.color(Slot::Accent1);

            int beatIndex = 0;
            for (float x = startX; x <= endX; x += beatSpacingUnits, ++beatIndex) {
                if (x < 0.f) continue;

                if (!batch.empty()) batch += ';';
                batch += fmt::format(
                    "1,1006,2,{:.2f},3,{:.2f},7,{},8,{},9,{},45,0.020,46,0.040,47,0.220,51,{},52,0",
                    x, triggerY, glowPulseCol.r, glowPulseCol.g, glowPulseCol.b, channelFor(Slot::Glow)
                );

                if (beatIndex % 4 == 0) {
                    int br = std::min(255, preset.atmosphere.bg.r + bgPulseCol.r / 5);
                    int bg = std::min(255, preset.atmosphere.bg.g + bgPulseCol.g / 5);
                    int bb = std::min(255, preset.atmosphere.bg.b + bgPulseCol.b / 5);
                    batch += fmt::format(
                        ";1,1006,2,{:.2f},3,{:.2f},7,{},8,{},9,{},45,0.030,46,0.050,47,0.300,51,1000,52,0",
                        x, triggerY + 30.f, br, bg, bb
                    );
                }
            }
        }

        if (batch.empty()) {
            return {false, 0, "No decoration objects were generated."};
        }

        float expectedX = 0.f, expectedY = 0.f;
        {
            size_t p2 = batch.find(",2,");
            size_t p3 = batch.find(",3,");
            if (p2 != std::string::npos && p3 != std::string::npos) {
                expectedX = std::strtof(batch.c_str() + p2 + 3, nullptr);
                expectedY = std::strtof(batch.c_str() + p3 + 3, nullptr);
            }
        }

        auto* created = editor->createObjectsFromString(batch, true, true);
        int count = created ? static_cast<int>(created->count()) : 0;

        if (created && count > 0) {
            if (auto* firstObj = static_cast<GameObject*>(created->objectAtIndex(0))) {
                float dx = expectedX - firstObj->getPositionX();
                float dy = expectedY - firstObj->getPositionY();
                if (std::abs(dx) > 0.1f || std::abs(dy) > 0.1f) {
                    for (auto* obj : CCArrayExt<GameObject*>(created)) {
                        if (obj && editor->m_editorUI) {
                            editor->m_editorUI->moveObject(obj, {dx, dy});
                        }
                    }
                }
            }

            // Replace old raw layout objects cleanly
            for (auto* oldBlock : solidBlocks) {
                if (oldBlock) editor->removeObject(oldBlock, true);
            }
            for (auto* oldSpike : spikes) {
                if (oldSpike) editor->removeObject(oldSpike, true);
            }
            for (auto* oldSaw : saws) {
                if (oldSaw) editor->removeObject(oldSaw, true);
            }

            if (auto* undoObj = UndoObject::createWithArray(created, UndoCommand::New)) {
                if (editor->m_undoObjects) {
                    editor->m_undoObjects->addObject(undoObj);
                }
            }
            if (editor->m_editorUI) {
                editor->m_editorUI->updateButtons();
            }
        }

        return {true, count, fmt::format("{}: replaced layout with {} decorated objects!", preset.displayName, count)};
    }

} // namespace adm

