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
        constexpr int kHiddenLayoutGroup = 999;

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
                case 83: case 211: case 467: case 468: case 469: case 470:
                case 915: case 997:
                    return true;
                default:
                    return (id >= 1 && id <= 7) || (id >= 467 && id <= 472);
            }
        }

        bool isSlabObject(int id) {
            return id == 40 || id == 369 || id == 370 || id == 658 || id == 659 || id == 660;
        }

        bool isSlope45Object(int id) {
            return (id >= 289 && id <= 292) || (id >= 710 && id <= 713) || (id >= 1338 && id <= 1341);
        }

        bool isSlopeHighObject(int id) {
            return (id >= 293 && id <= 299) || (id >= 714 && id <= 721) || (id >= 1342 && id <= 1349);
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

        void hideLayoutObject(GameObject* obj) {
            if (!obj) return;
            obj->m_isHide = true;
            obj->addToGroup(kHiddenLayoutGroup);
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

        // Draws a directional glowing arrow emblem at (cx, cy)
        void appendGlowArrow(std::string& out, float cx, float cy, float angleDeg, float size, int colMain, int colGlow) {
            float rad = angleDeg * 3.14159265f / 180.f;
            float cosA = std::cos(rad);
            float sinA = std::sin(rad);

            // Soft additive glow behind arrow
            appendPart(out, Obj::GlowOrb, cx, cy, 0.f, size * 2.2f, size * 2.2f, -6, LB3, colGlow, 0, true);

            // Center shaft
            appendPart(out, Obj::LineBeam, cx, cy, angleDeg, size * 0.95f, size * 0.14f, -3, LB3, colMain, 0, true);

            // Arrowhead wings (+45 and -45 deg from tip)
            float tipX = cx + cosA * (size * 11.f);
            float tipY = cy + sinA * (size * 11.f);
            float wingOff = size * 5.5f;
            float w1x = tipX - std::cos((angleDeg + 35.f) * 3.14159265f / 180.f) * wingOff;
            float w1y = tipY - std::sin((angleDeg + 35.f) * 3.14159265f / 180.f) * wingOff;
            float w2x = tipX - std::cos((angleDeg - 35.f) * 3.14159265f / 180.f) * wingOff;
            float w2y = tipY - std::sin((angleDeg - 35.f) * 3.14159265f / 180.f) * wingOff;

            appendPart(out, Obj::LineBeam, w1x, w1y, angleDeg + 38.f, size * 0.55f, size * 0.13f, -2, LB3, colMain, 0, true);
            appendPart(out, Obj::LineBeam, w2x, w2y, angleDeg - 38.f, size * 0.55f, size * 0.13f, -2, LB3, colMain, 0, true);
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
        std::vector<GameObject*> slabs;
        std::vector<GameObject*> slopes45;
        std::vector<GameObject*> slopesHigh;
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
            } else if (isSlabObject(id)) {
                slabs.push_back(obj);
            } else if (isSlope45Object(id)) {
                slopes45.push_back(obj);
            } else if (isSlopeHighObject(id)) {
                slopesHigh.push_back(obj);
            } else if (isSpikeObject(id)) {
                spikes.push_back(obj);
            } else if (isSawObject(id)) {
                saws.push_back(obj);
            }
        }

        if (!hasAnyObject || (solidBlocks.empty() && slabs.empty() && slopes45.empty() && slopesHigh.empty() && spikes.empty() && saws.empty())) {
            return {false, 0, "Place some blocks, slabs, slopes, spikes, or saws in your layout first!"};
        }

        configurePalette(editor, preset, applyColors, applyAtmosphere);

        std::string batch;
        batch.reserve(131072);

        // Alpha trigger at X=0 to make Group 999 (the original layout) 100% invisible in-game
        batch += fmt::format("1,1007,2,0.00,3,{:.2f},51,{},10,0.00,35,0.00", maxY + 300.f, kHiddenLayoutGroup);

        // Identify interior filler blocks (blocks surrounded on top & bottom) and group them into up to 6x2 Mega-Designs!
        std::unordered_set<CellCoord, CellHash> fillerSet;
        for (auto const& c : solidGrid) {
            if (solidGrid.contains({c.gx, c.gy + 1}) && solidGrid.contains({c.gx, c.gy - 1})) {
                fillerSet.insert(c);
            }
        }

        std::unordered_set<CellCoord, CellHash> claimedMega;
        std::vector<CellCoord> sortedFillers(fillerSet.begin(), fillerSet.end());
        std::sort(sortedFillers.begin(), sortedFillers.end(), [](CellCoord const& a, CellCoord const& b) {
            return (a.gy != b.gy) ? (a.gy < b.gy) : (a.gx < b.gx);
        });

        int megaVariant = 0;
        for (auto const& start : sortedFillers) {
            if (claimedMega.contains(start)) continue;

            // Expand width up to 6 tiles
            int w = 1;
            while (w < 6 && fillerSet.contains({start.gx + w, start.gy}) && !claimedMega.contains({start.gx + w, start.gy})) {
                ++w;
            }

            // Expand height up to 2 tiles if full width matches
            int h = 1;
            if (w >= 2) {
                bool row2Ok = true;
                for (int dx = 0; dx < w; ++dx) {
                    CellCoord c2{start.gx + dx, start.gy + 1};
                    if (!fillerSet.contains(c2) || claimedMega.contains(c2)) {
                        row2Ok = false;
                        break;
                    }
                }
                if (row2Ok) h = 2;
            }

            if (w >= 3) {
                for (int dx = 0; dx < w; ++dx) {
                    for (int dy = 0; dy < h; ++dy) {
                        claimedMega.insert({start.gx + dx, start.gy + dy});
                    }
                }

                float cx = (start.gx + (w - 1) * 0.5f) * kGridSize + 15.f;
                float cy = (start.gy + (h - 1) * 0.5f) * kGridSize + 15.f;
                float spanW = static_cast<float>(w);
                float spanH = static_cast<float>(h);

                // Massive continuous Mega-Filler Design spanning W x H tiles!
                appendPart(batch, Obj::GlowOrb, cx, cy, 0.f, spanW * 1.15f, spanH * 1.35f, -5, LB3, channelFor(Slot::Glow), 0, true);
                appendPart(batch, Obj::BevelBlock, cx, cy, 0.f, spanW * 0.94f, spanH * 0.90f, -2, LB2, channelFor(Slot::Shadow), 0, true);
                appendPart(batch, Obj::RimLine, cx, cy + (spanH * 13.5f), 0.f, spanW * 0.96f, 0.10f, 3, LB1, channelFor(Slot::Accent1), 0, true);
                appendPart(batch, Obj::RimLine, cx, cy - (spanH * 13.5f), 0.f, spanW * 0.96f, 0.10f, 3, LB1, channelFor(Slot::Accent1), 0, true);

                float diagAngle = std::atan2(spanH, spanW) * 180.f / 3.14159265f;
                float diagLen = std::hypot(spanW, spanH) * 0.92f;
                if (megaVariant % 2 == 0) {
                    // Giant X-truss + glowing core emblem
                    appendPart(batch, Obj::LineBeam, cx, cy, diagAngle, diagLen, 0.14f, 1, LB1, channelFor(Slot::Outline), 0, true);
                    appendPart(batch, Obj::LineBeam, cx, cy, -diagAngle, diagLen, 0.14f, 1, LB1, channelFor(Slot::Outline), 0, true);
                    appendPart(batch, Obj::StarCross, cx, cy, 45.f, spanH * 0.65f, spanH * 0.65f, 4, LB1, channelFor(Slot::Highlight), 0, true);
                } else {
                    // Massive glowing core conduit + twin vertical pillars
                    appendPart(batch, Obj::LineBeam, cx, cy, 0.f, spanW * 0.90f, 0.22f, 1, LB1, channelFor(Slot::Accent1), 0, true);
                    appendPart(batch, Obj::LineBeam, cx, cy, 0.f, spanW * 0.88f, 0.07f, 2, LB1, channelFor(Slot::Highlight), 0, true);
                    appendPart(batch, Obj::BevelBlock, cx, cy, 45.f, spanH * 0.68f, spanH * 0.68f, 3, LB1, channelFor(Slot::Accent2), 0, true);
                }
                ++megaVariant;
            }
        }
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

        // 1. Full Blocks (skipping internal detail on blocks already covered by a 6x2 Mega-Design)
        for (size_t i = 0; i < solidBlocks.size(); ++i) {
            auto* block = solidBlocks.at(i);
            auto pos = block->getPosition();
            int gx = static_cast<int>(std::round((pos.x - 15.f) / kGridSize));
            int gy = static_cast<int>(std::round((pos.y - 15.f) / kGridSize));

            bool expTop = !solidGrid.contains({gx, gy + 1});
            bool expBottom = !solidGrid.contains({gx, gy - 1});
            bool expLeft = !solidGrid.contains({gx - 1, gy});
            bool expRight = !solidGrid.contains({gx + 1, gy});

            appendPart(batch, Obj::SolidBlock, pos.x, pos.y, 0.f, 1.0f, 1.0f, -4, LB3, channelFor(Slot::Base), 0, true);

            if (!claimedMega.contains({gx, gy}) && unitDist(rng) <= density) {
                const std::vector<const BlockDesign*>* pool = &anyDesigns;
                if (expTop && !topDesigns.empty()) {
                    pool = &topDesigns;
                } else if (expBottom && !bottomDesigns.empty() && unitDist(rng) < 0.70f) {
                    pool = &bottomDesigns;
                }

                size_t pick = 0;
                if (options.blockVariety && pool->size() > 1) {
                    size_t hashIdx = static_cast<size_t>((std::abs(gx * 7 + gy * 13) + (i % 5)) % pool->size());
                    pick = hashIdx;
                    if (auto it = chosenDesignIndex.find({gx - 1, gy}); it != chosenDesignIndex.end() && it->second == pick) {
                        pick = (pick + 1) % pool->size();
                    }
                    if (auto it2 = chosenDesignIndex.find({gx, gy - 1}); it2 != chosenDesignIndex.end() && it2->second == pick) {
                        pick = (pick + 2) % pool->size();
                    }
                }
                chosenDesignIndex[{gx, gy}] = pick;

                bool mirrorTile = options.blockVariety && ((gx + gy) % 2 != 0);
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
                    float px = mirrorTile ? -part.x : part.x;
                    bool fx = ((part.flags & FlagFlipX) != 0) ^ mirrorTile;

                    appendPart(
                        batch, part.objectId,
                        pos.x + px * kGridSize, pos.y + part.y * kGridSize,
                        part.rotation, sx, sy, part.zOrder, part.zLayer,
                        mainCol, detailCol, true,
                        fx, (part.flags & FlagFlipY) != 0
                    );
                }
            }

            float rimThick = 0.08f * preset.atmosphere.outlineThickness;
            int outCol = channelFor(Slot::Outline);
            if (expTop) appendPart(batch, Obj::RimLine, pos.x, pos.y + 14.0f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, true);
            if (expBottom) appendPart(batch, Obj::RimLine, pos.x, pos.y - 14.0f, 0.f, 1.0f, rimThick, 6, LB1, outCol, 0, true);
            if (expLeft) appendPart(batch, Obj::RimLine, pos.x - 14.0f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, true);
            if (expRight) appendPart(batch, Obj::RimLine, pos.x + 14.0f, pos.y, 90.f, 1.0f, rimThick, 6, LB1, outCol, 0, true);
        }

        // 2. Half Slabs
        for (size_t i = 0; i < slabs.size(); ++i) {
            auto* slab = slabs.at(i);
            auto pos = slab->getPosition();
            float rot = slab->getRotation();
            float sx = std::abs(slab->getScaleX());
            float sy = std::abs(slab->getScaleY());
            bool fx = slab->isFlipX();
            bool fy = slab->isFlipY();

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, rot, 1.25f * sx * preset.atmosphere.glowScale, 0.78f * sy * preset.atmosphere.glowScale, -6, LB4, channelFor(Slot::Glow), 0, true);
            appendPart(batch, Obj::HalfSlab, pos.x, pos.y, rot, sx, sy, -3, LB3, channelFor(Slot::Base), 0, true, fx, fy);
            appendPart(batch, Obj::HalfSlab, pos.x, pos.y, rot, 0.86f * sx, 0.76f * sy, -1, LB2, channelFor(Slot::Fill), 0, true, fx, fy);
            appendPart(batch, Obj::LineBeam, pos.x, pos.y, rot, 0.88f * sx, 0.09f * sy, 2, LB1, (i % 2 == 0) ? channelFor(Slot::Accent1) : channelFor(Slot::Detail), 0, true);
            appendPart(batch, Obj::RimLine, pos.x, pos.y + (fy ? -6.5f : 6.5f), rot, 0.98f * sx, 0.10f * sy, 5, LB1, channelFor(Slot::Highlight), 0, true);
        }

        // 3. 45-Degree Slopes
        for (size_t i = 0; i < slopes45.size(); ++i) {
            auto* slope = slopes45.at(i);
            auto pos = slope->getPosition();
            float rot = slope->getRotation();
            float sx = std::abs(slope->getScaleX());
            float sy = std::abs(slope->getScaleY());
            bool fx = slope->isFlipX();
            bool fy = slope->isFlipY();

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, rot, 1.35f * sx * preset.atmosphere.glowScale, 1.35f * sy * preset.atmosphere.glowScale, -6, LB4, channelFor(Slot::Glow), 0, true);
            appendPart(batch, Obj::Slope45, pos.x, pos.y, rot, sx, sy, -3, LB3, channelFor(Slot::Base), 0, true, fx, fy);
            appendPart(batch, Obj::Slope45, pos.x, pos.y, rot, 0.82f * sx, 0.82f * sy, -1, LB2, channelFor(Slot::Fill), 0, true, fx, fy);
            appendPart(batch, Obj::Slope45, pos.x, pos.y, rot, 0.56f * sx, 0.56f * sy, 1, LB2, (i % 2 == 0) ? channelFor(Slot::Detail) : channelFor(Slot::Accent1), 0, true, fx, fy);
            appendPart(batch, Obj::StarCross, pos.x, pos.y, rot + 45.f, 0.24f * sx, 0.24f * sy, 4, LB1, channelFor(Slot::Highlight), 0, true);
        }

        // 4. 2x1 High Slopes
        for (size_t i = 0; i < slopesHigh.size(); ++i) {
            auto* slope = slopesHigh.at(i);
            auto pos = slope->getPosition();
            float rot = slope->getRotation();
            float sx = std::abs(slope->getScaleX());
            float sy = std::abs(slope->getScaleY());
            bool fx = slope->isFlipX();
            bool fy = slope->isFlipY();

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, rot, 1.75f * sx * preset.atmosphere.glowScale, 1.25f * sy * preset.atmosphere.glowScale, -6, LB4, channelFor(Slot::Glow), 0, true);
            appendPart(batch, Obj::SlopeHigh, pos.x, pos.y, rot, sx, sy, -3, LB3, channelFor(Slot::Base), 0, true, fx, fy);
            appendPart(batch, Obj::SlopeHigh, pos.x, pos.y, rot, 0.84f * sx, 0.80f * sy, -1, LB2, channelFor(Slot::Fill), 0, true, fx, fy);
            appendPart(batch, Obj::SlopeHigh, pos.x, pos.y, rot, 0.58f * sx, 0.54f * sy, 1, LB2, (i % 2 == 0) ? channelFor(Slot::Accent1) : channelFor(Slot::Accent2), 0, true, fx, fy);
            appendPart(batch, Obj::StarCross, pos.x, pos.y, rot + 26.5f, 0.26f * sx, 0.26f * sy, 4, LB1, channelFor(Slot::Highlight), 0, true);
        }
        // 5. Spikes (preserves rotation AND X/Y flips so ceiling spikes always point down!)
        for (auto* spike : spikes) {
            auto pos = spike->getPosition();
            float rot = spike->getRotation();
            float sx = std::abs(spike->getScaleX());
            float sy = std::abs(spike->getScaleY());
            bool fx = spike->isFlipX();
            bool fy = spike->isFlipY();
            int id = spike->m_objectID;

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, rot, 1.05f * sx * preset.atmosphere.glowScale, 1.05f * sy * preset.atmosphere.glowScale, -4, LB3, channelFor(Slot::Glow), 0, true, fx, fy);
            appendPart(batch, id, pos.x, pos.y, rot, sx, sy, 2, LB1, channelFor(Slot::Outline), 0, true, fx, fy);
            appendPart(batch, id, pos.x, pos.y, rot, 0.68f * sx, 0.68f * sy, 4, LB1, channelFor(Slot::Accent1), 0, true, fx, fy);
            appendPart(batch, id, pos.x, pos.y, rot, 0.34f * sx, 0.34f * sy, 6, LB1, channelFor(Slot::Highlight), 0, true, fx, fy);
        }

        // 6. Saws
        for (auto* saw : saws) {
            auto pos = saw->getPosition();
            float rot = saw->getRotation();
            float sx = std::abs(saw->getScaleX());
            float sy = std::abs(saw->getScaleY());
            int id = saw->m_objectID;

            appendPart(batch, Obj::GlowOrb, pos.x, pos.y, 0.f, 1.65f * sx * preset.atmosphere.glowScale, 1.65f * sy * preset.atmosphere.glowScale, -5, LB3, channelFor(Slot::Glow), 0, true);
            appendPart(batch, id, pos.x, pos.y, rot, sx, sy, 1, LB1, channelFor(Slot::Outline), 0, true);
            appendPart(batch, id, pos.x, pos.y, rot + 22.5f, 0.72f * sx, 0.72f * sy, 3, LB1, channelFor(Slot::Accent1), 0, true);
            appendPart(batch, Obj::StarCross, pos.x, pos.y, 0.f, 0.50f * sx, 0.50f * sy, 6, LB1, channelFor(Slot::Highlight), 0, true);
        }

        // 7. Custom Hell Background (ACHERON STYLE ONLY!)
        if (options.semiBackgrounds && options.style == StyleId::Acheron) {
            float spanStart = std::max(0.f, minX - 120.f);
            float spanEnd = maxX + 240.f;
            float baseGroundY = std::max(45.f, minY - 30.f);

            std::uniform_real_distribution<float> stepDist(140.f, 210.f);
            std::uniform_real_distribution<float> spireH(4.2f, 7.2f);
            std::uniform_real_distribution<float> spireW(0.55f, 1.05f);

            int idx = 0;
            for (float x = spanStart; x <= spanEnd; x += stepDist(rng), ++idx) {
                float h = spireH(rng);
                float w = spireW(rng);

                appendPart(batch, Obj::LineBeam, x, baseGroundY + (h * 16.f), 90.f, h * 1.35f, w * 1.8f, -18, LB4, channelFor(Slot::Shadow), 0, true);
                appendPart(batch, Obj::LineBeam, x + 46.f, baseGroundY + (h * 13.f), 90.f, h, w * 1.2f, -14, LB3, channelFor(Slot::Fill), 0, true);
                appendPart(batch, Obj::LineBeam, x + 42.f, baseGroundY + (h * 13.f), 90.f, h * 0.96f, 0.16f, -12, LB3, channelFor(Slot::Accent1), 0, true);
                appendPart(batch, Obj::CloudPuff, x + 20.f, baseGroundY + 25.f, 0.f, 2.8f, 1.1f, -16, LB4, channelFor(Slot::Accent2), 0, true);
                appendPart(batch, Obj::GlowOrb, x + 45.f, baseGroundY + (h * 15.f), 0.f, 2.6f, 2.6f, -19, LB4, channelFor(Slot::Glow), 0, true);

                if (idx % 2 == 0) {
                    float skyY = baseGroundY + (h * 26.f) + 45.f;
                    appendPart(batch, Obj::GlowOrb, x + 24.f, skyY, 0.f, 2.2f, 2.2f, -17, LB4, channelFor(Slot::Accent1), 0, true);
                    appendPart(batch, Obj::BevelBlock, x + 24.f, skyY, 45.f, 1.15f, 1.15f, -15, LB4, channelFor(Slot::Shadow), 0, true);
                    appendPart(batch, Obj::StarCross, x + 24.f, skyY, 45.f, 0.55f, 0.55f, -13, LB3, channelFor(Slot::Highlight), 0, true);
                }
            }
        }
        // 8. Upgraded Safe-Zone Air Deco (Slopes + Beveled Blocks + Glowing Arrows + Halo)
        if (options.safeZoneAirDeco) {
            int minGX = static_cast<int>(std::floor(minX / kGridSize));
            int maxGX = static_cast<int>(std::ceil(maxX / kGridSize)) + 2;
            int minGY = std::max(2, static_cast<int>(std::floor(minY / kGridSize)) - 2);
            int maxGY = static_cast<int>(std::ceil(maxY / kGridSize)) + 5;

            std::uniform_real_distribution<float> sizeDist(0.42f, 0.65f);
            int clusterIdx = 0;

            for (int gx = minGX; gx <= maxGX; gx += 5) {
                for (int gy = minGY; gy <= maxGY; gy += 5) {
                    if (safeZoneGrid.contains({gx, gy})) continue;
                    if (unitDist(rng) > 0.34f) continue;

                    float wx = gx * kGridSize + 15.f;
                    float wy = gy * kGridSize + 15.f;
                    float s = sizeDist(rng);

                    appendPart(batch, Obj::GlowOrb, wx, wy, 0.f, s * 2.8f, s * 2.8f, -8, LB4, channelFor(Slot::Glow), 0, true);

                    if (clusterIdx % 2 == 0) {
                        appendPart(batch, Obj::BevelBlock, wx, wy, 0.f, s, s, -5, LB3, channelFor(Slot::Shadow), 0, true);
                        appendPart(batch, Obj::Slope45, wx, wy + (s * 24.f), 0.f, s, s * 0.85f, -4, LB3, channelFor(Slot::Detail), 0, true, false, false);
                        appendPart(batch, Obj::Slope45, wx, wy - (s * 24.f), 0.f, s, s * 0.85f, -4, LB3, channelFor(Slot::Detail), 0, true, true, true);
                        appendGlowArrow(batch, wx + (s * 22.f), wy, 0.f, s * 0.85f, channelFor(Slot::Accent1), channelFor(Slot::Highlight));
                    } else {
                        appendPart(batch, Obj::BevelBlock, wx, wy, 45.f, s * 0.95f, s * 0.95f, -5, LB3, channelFor(Slot::Fill), 0, true);
                        appendPart(batch, Obj::StarCross, wx, wy, 45.f, s * 0.65f, s * 0.65f, -3, LB3, channelFor(Slot::Highlight), 0, true);
                        appendGlowArrow(batch, wx, wy + (s * 24.f), 45.f, s * 0.80f, channelFor(Slot::Accent2), channelFor(Slot::Glow));
                    }
                    ++clusterIdx;
                }
            }
        }

        // 9. Beat-Synced Pulse Triggers (ID 1006)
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

            for (auto* obj : solidBlocks) hideLayoutObject(obj);
            for (auto* obj : slabs) hideLayoutObject(obj);
            for (auto* obj : slopes45) hideLayoutObject(obj);
            for (auto* obj : slopesHigh) hideLayoutObject(obj);
            for (auto* obj : spikes) hideLayoutObject(obj);
            for (auto* obj : saws) hideLayoutObject(obj);

            if (auto* undoObj = UndoObject::createWithArray(created, UndoCommand::New)) {
                if (editor->m_undoObjects) {
                    editor->m_undoObjects->addObject(undoObj);
                }
            }
            if (editor->m_editorUI) {
                editor->m_editorUI->updateButtons();
            }
        }

        return {true, count, fmt::format("{}: layered {} objects over hidden layout!", preset.displayName, count)};
    }

} // namespace adm
