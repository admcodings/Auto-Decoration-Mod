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

        GameObject* spawnPart(
            LevelEditorLayer* editor, CCArray* createdList, int objId,
            float x, float y, float rot, float scaleX, float scaleY,
            int zOrder, int zLayer, int mainCol, int detailCol,
            bool noTouch, bool flipX = false, bool flipY = false
        ) {
            auto* obj = editor->createObject(objId, {x, y}, false);
            if (!obj) return nullptr;

            obj->setPosition({x, y});
            obj->setRotation(rot);
            obj->m_scaleX = scaleX;
            obj->m_scaleY = scaleY;
            obj->setScaleX(flipX ? -scaleX : scaleX);
            obj->setScaleY(flipY ? -scaleY : scaleY);
            obj->m_zOrder = zOrder;
            obj->m_zLayer = static_cast<ZLayer>(zLayer);
            obj->m_isNoTouch = noTouch;

            if (obj->m_baseColor) obj->m_baseColor->m_colorID = mainCol;
            if (detailCol > 0 && obj->m_detailColor) obj->m_detailColor->m_colorID = detailCol;

            obj->updateMainColor();
            obj->updateSecondaryColor();

            if (createdList) createdList->addObject(obj);
            return obj;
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

        auto* created = CCArray::create();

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

                spawnPart(
                    editor, created, part.objectId,
                    pos.x + part.x * kGridSize, pos.y + part.y * kGridSize,
                    part.rotation, sx, sy, part.zOrder, part.zLayer,
                    mainCol, detailCol, noTouch,
                    (part.flags & FlagFlipX) != 0, (part.flags & FlagFlipY) != 0
                );
            }

            float rimThick = 0.08f * preset.atmosphere.outlineThickness;
            int outCol = channelFor(Slot::Outline);
            if (expTop) spawnPart(editor, created, Obj::RimLine, pos.x, pos.y + 14.0f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            if (expBottom) spawnPart(editor, created, Obj::RimLine, pos.x, pos.y - 14.0f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            if (expLeft) spawnPart(editor, created, Obj::RimLine, pos.x - 14.0f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
            if (expRight) spawnPart(editor, created, Obj::RimLine, pos.x + 14.0f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, noTouch);
        }
        // 4. Customowe kolce
        for (auto* spike : spikes) {
            auto pos = spike->getPosition();
            float rot = spike->getRotation();
            float sx = std::abs(spike->getScaleX());
            float sy = std::abs(spike->getScaleY());
            int id = spike->m_objectID;

            spawnPart(editor, created, Obj::GlowOrb, pos.x, pos.y, rot, 0.85f * sx * preset.atmosphere.glowScale, 0.85f * sy * preset.atmosphere.glowScale, -4, LB3, channelFor(Slot::Glow), 0, noTouch);
            spawnPart(editor, created, id, pos.x, pos.y, rot, 0.72f * sx, 0.72f * sy, 3, LB1, channelFor(Slot::Accent1), 0, noTouch);
            spawnPart(editor, created, id, pos.x, pos.y, rot, 0.38f * sx, 0.38f * sy, 5, LB1, channelFor(Slot::Highlight), 0, noTouch);
        }

        // 5. Customowe piły
        for (auto* saw : saws) {
            auto pos = saw->getPosition();
            float rot = saw->getRotation();
            float sx = std::abs(saw->getScaleX());
            float sy = std::abs(saw->getScaleY());
            int id = saw->m_objectID;

            spawnPart(editor, created, Obj::GlowOrb, pos.x, pos.y, 0.f, 1.45f * sx * preset.atmosphere.glowScale, 1.45f * sy * preset.atmosphere.glowScale, -5, LB3, channelFor(Slot::Glow), 0, noTouch);
            spawnPart(editor, created, id, pos.x, pos.y, rot + 22.5f, 0.74f * sx, 0.74f * sy, 2, LB1, channelFor(Slot::Accent1), 0, noTouch);
            spawnPart(editor, created, id, pos.x, pos.y, rot, 0.44f * sx, 0.44f * sy, 4, LB1, channelFor(Slot::Accent2), 0, noTouch);
            spawnPart(editor, created, Obj::StarCross, pos.x, pos.y, 0.f, 0.48f * sx, 0.48f * sy, 6, LB1, channelFor(Slot::Highlight), 0, noTouch);
        }

        // 6. Tło (strzeliste szczyty lodowców / kryształów)
        if (options.semiBackgrounds) {
            float spanStart = std::max(0.f, minX - 90.f);
            float spanEnd = maxX + 180.f;
            float baseGroundY = std::max(45.f, minY - 30.f);

            std::uniform_real_distribution<float> stepDist(160.f, 260.f);
            std::uniform_real_distribution<float> spireH(2.8f, 5.2f);
            std::uniform_real_distribution<float> spireW(1.8f, 3.2f);

            for (float x = spanStart; x <= spanEnd; x += stepDist(rng)) {
                float h = spireH(rng);
                float w = spireW(rng);

                spawnPart(editor, created, Obj::IceShard, x, baseGroundY + (h * 14.f), 0.f, w * 1.3f, h * 1.25f, -15, LB4, channelFor(Slot::Shadow), 0, true);
                spawnPart(editor, created, Obj::IceShard, x + 48.f, baseGroundY + (h * 11.f), 0.f, w, h, -10, LB3, channelFor(Slot::Detail), 0, true);
            }
        }

        // 7. Dekoracje w wolnym powietrzu (tylko płatki śniegu i gwiazdki)
        if (options.safeZoneAirDeco) {
            int minGX = static_cast<int>(std::floor(minX / kGridSize)) - 1;
            int maxGX = static_cast<int>(std::ceil(maxX / kGridSize)) + 4;
            int minGY = std::max(2, static_cast<int>(std::floor(minY / kGridSize)) - 3);
            int maxGY = static_cast<int>(std::ceil(maxY / kGridSize)) + 5;

            std::uniform_real_distribution<float> rotDist(0.f, 90.f);
            std::uniform_real_distribution<float> sizeDist(0.18f, 0.34f);

            for (int gx = minGX; gx <= maxGX; gx += 4) {
                for (int gy = minGY; gy <= maxGY; gy += 4) {
                    if (safeZoneGrid.contains({gx, gy})) continue;
                    if (unitDist(rng) > 0.32f) continue;

                    float wx = gx * kGridSize + 15.f;
                    float wy = gy * kGridSize + 15.f;
                    float s = sizeDist(rng);
                    float r = rotDist(rng);

                    Slot airSlot = (unitDist(rng) < 0.6f) ? Slot::Highlight : Slot::Accent1;

                    spawnPart(editor, created, Obj::StarCross, wx, wy, r, s, s, -5, LB3, channelFor(airSlot), 0, true);
                    spawnPart(editor, created, Obj::GlowOrb, wx, wy, 0.f, s * 1.8f, s * 1.8f, -6, LB4, channelFor(Slot::Glow), 0, true);
                }
            }
        }

        // 8. Beat-Synced Pulse Triggers (ID 1006)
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

                if (auto* t = editor->createObject(1006, {x, triggerY}, false)) {
                    t->setPosition({x, triggerY});
                    t->m_pulseTarget = channelFor(Slot::Glow);
                    t->m_pulseMode = 0;
                    t->m_triggerRed = glowPulseCol.r;
                    t->m_triggerGreen = glowPulseCol.g;
                    t->m_triggerBlue = glowPulseCol.b;
                    t->m_fadeInDuration = 0.02f;
                    t->m_holdDuration = 0.04f;
                    t->m_fadeOutDuration = 0.22f;
                    created->addObject(t);
                }

                if (beatIndex % 4 == 0) {
                    if (auto* tBg = editor->createObject(1006, {x, triggerY + 30.f}, false)) {
                        tBg->setPosition({x, triggerY + 30.f});
                        tBg->m_pulseTarget = 1000;
                        tBg->m_pulseMode = 0;
                        tBg->m_triggerRed = static_cast<uint8_t>(std::min(255, preset.atmosphere.bg.r + bgPulseCol.r / 5));
                        tBg->m_triggerGreen = static_cast<uint8_t>(std::min(255, preset.atmosphere.bg.g + bgPulseCol.g / 5));
                        tBg->m_triggerBlue = static_cast<uint8_t>(std::min(255, preset.atmosphere.bg.b + bgPulseCol.b / 5));
                        tBg->m_fadeInDuration = 0.03f;
                        tBg->m_holdDuration = 0.05f;
                        tBg->m_fadeOutDuration = 0.30f;
                        created->addObject(tBg);
                    }
                }
            }
        }

        int count = static_cast<int>(created->count());
        if (count == 0) {
            return {false, 0, "No decoration objects were generated."};
        }

        if (auto* undoObj = UndoObject::createWithArray(created, UndoCommand::New)) {
            if (editor->m_undoObjects) {
                editor->m_undoObjects->addObject(undoObj);
            }
        }
        if (editor->m_editorUI) {
            editor->m_editorUI->updateButtons();
        }

        return {true, count, fmt::format("{}: decorated with {} objects!", preset.displayName, count)};
    }

} // namespace adm
