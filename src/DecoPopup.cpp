#include "DecoPopup.hpp"

#include "BlockLibrary.hpp"
#include "StyleEngine.hpp"

#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace adm {

    namespace {

        constexpr float kWidth = 440.f;
        constexpr float kHeight = 330.f;
        constexpr float kPanelW = 400.f;
        constexpr float kPanelH = 192.f;
        constexpr float kPanelCenterY = 162.f;

        struct OptionInfo {
            char const* name;
            char const* description;
            char const* saveKey;
        };

        constexpr std::array<OptionInfo, 5> kOptions = {{
            {"Smart 10+ Block Variety Layering",
             "Mixes all 10+ block designs per style and avoids repeats side by side.",
             "opt-variety"},
            {"Semi-Backgrounds & Parallax",
             "Adds dim background layers behind the layout for depth.",
             "opt-backgrounds"},
            {"Safe-Zone Air Deco",
             "Floats decoration in empty air, away from the gameplay path.",
             "opt-airdeco"},
            {"Camera Vignette Framing",
             "Darkens the screen edges so the eye stays on the player.",
             "opt-vignette"},
            {"Beat-Synced Pulses",
             "Pulses glow layers on every beat using the BPM and start offset.",
             "opt-pulses"}
        }};

        struct SlotInfo {
            char const* name;
            char const* role;
        };

        constexpr std::array<SlotInfo, kSlotCount> kSlotInfo = {{
            {"Background", "backdrop and void tint"},
            {"Base", "main body color"},
            {"Fill", "dark inner fill"},
            {"Outline", "outer outline and rim"},
            {"Glow", "halo layers behind objects"},
            {"Accent 1", "primary accent"},
            {"Accent 2", "secondary accent"},
            {"Highlight", "specular, snow and hot spots"},
            {"Shadow", "darkest cuts and undersides"},
            {"Detail", "secondary body tone"}
        }};

        std::vector<std::string> wrapText(std::string const& text, size_t maxChars) {
            std::vector<std::string> lines;
            std::istringstream words(text);
            std::string word;
            std::string line;
            while (words >> word) {
                if (!line.empty() && line.size() + 1 + word.size() > maxChars) {
                    lines.push_back(line);
                    line.clear();
                }
                if (!line.empty()) {
                    line += ' ';
                }
                line += word;
            }
            if (!line.empty()) {
                lines.push_back(line);
            }
            return lines;
        }

        CCLabelBMFont* makeLabel(
            std::string const& text, char const* font, float scale, float maxWidth,
            CCPoint anchor, CCPoint pos, ccColor3B color = ccc3(255, 255, 255)
        ) {
            auto* label = CCLabelBMFont::create(text.c_str(), font);
            label->setAnchorPoint(anchor);
            label->setPosition(pos);
            label->setColor(color);
            label->setScale(scale);
            label->limitLabelWidth(maxWidth, scale, 0.2f);
            return label;
        }

        bool parseNumber(std::string const& text, double& out) {
            if (text.empty()) {
                return false;
            }
            char* end = nullptr;
            out = std::strtod(text.c_str(), &end);
            return end != nullptr && *end == '\0' && std::isfinite(out);
        }

        std::string numberToString(double value, size_t minDecimals) {
            auto s = fmt::format("{:.3f}", value);
            auto dot = s.find('.');
            size_t end = s.size();
            while (end > dot + 1 + minDecimals && s[end - 1] == '0') {
                --end;
            }
            s.resize(end);
            if (minDecimals == 0 && !s.empty() && s.back() == '.') {
                s.pop_back();
            }
            return s;
        }

        CCNode* makeTabNode(CCNode* root) {
            auto* node = CCNode::create();
            node->setContentSize(root->getContentSize());
            node->setPosition({0.f, 0.f});
            root->addChild(node);
            return node;
        }

        CCMenu* makeMenu(CCNode* parent) {
            auto* menu = CCMenu::create();
            menu->setPosition({0.f, 0.f});
            parent->addChild(menu);
            return menu;
        }

        CCNode* makeStyleSprite(StylePreset const& preset, bool active) {
            auto* spr = ButtonSprite::create(
                preset.displayName, 176, true, "bigFont.fnt",
                active ? "GJ_button_01.png" : "GJ_button_04.png", 38.f, 0.5f
            );

            constexpr std::array<Slot, 4> swatchSlots = {Slot::Base, Slot::Outline, Slot::Accent1, Slot::Accent2};
            constexpr float swatchW = 16.f;
            constexpr float swatchH = 4.f;
            constexpr float gap = 3.f;
            float total = swatchSlots.size() * swatchW + (swatchSlots.size() - 1) * gap;
            float startX = (spr->getContentSize().width - total) / 2.f;

            for (size_t i = 0; i < swatchSlots.size(); ++i) {
                auto const& c = preset.color(swatchSlots[i]);
                auto* swatch = CCLayerColor::create(ccColor4B{c.r, c.g, c.b, 255}, swatchW, swatchH);
                swatch->setPosition({startX + i * (swatchW + gap), 3.f});
                spr->addChild(swatch, 5);
            }
            return spr;
        }

    } // namespace 
DecoPopup* DecoPopup::create() {
        auto* ret = new DecoPopup();
        if (ret->initAnchored(kWidth, kHeight, "GJ_square02.png")) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool DecoPopup::setup() {
        this->setTitle("Auto Decoration Mod");

        m_selectedStyle = StyleId::Artemis13;
        if (auto const* preset = findPresetByName(Mod::get()->getSettingValue<std::string>("default-style"))) {
            m_selectedStyle = preset->id;
        }
        if (Mod::get()->hasSavedValue("last-style")) {
            int saved = Mod::get()->getSavedValue<int>("last-style");
            if (saved >= 0 && saved < kStyleCount) {
                m_selectedStyle = static_cast<StyleId>(saved);
            }
        }

        m_root = CCNode::create();
        m_root->setContentSize({kWidth, kHeight});
        m_root->setAnchorPoint({0.5f, 0.5f});
        m_mainLayer->addChildAtPosition(m_root, Anchor::Center);

        auto* panel = CCScale9Sprite::create("square02b_001.png", {0.f, 0.f, 80.f, 80.f});
        panel->setColor(ccc3(0, 0, 0));
        panel->setOpacity(100);
        panel->setContentSize({kPanelW, kPanelH});
        panel->setPosition({kWidth / 2.f, kPanelCenterY});
        m_root->addChild(panel);

        this->buildTabBar();
        this->buildStyleTab();
        this->buildAtmosphereTab();
        this->buildGuideTab();
        this->buildDecorateButton();

        this->selectTab(Tab::Styles);
        return true;
    }

    void DecoPopup::buildTabBar() {
        auto* menu = makeMenu(m_root);

        constexpr std::array<char const*, kTabCount> names = {"Style Presets", "Atmosphere & Sync", "How to Use"};
        for (int i = 0; i < kTabCount; ++i) {
            auto* off = ButtonSprite::create(names[i], 130, true, "bigFont.fnt", "GJ_button_04.png", 28.f, 0.4f);
            auto* on = ButtonSprite::create(names[i], 130, true, "bigFont.fnt", "GJ_button_02.png", 28.f, 0.4f);

            auto* toggler = CCMenuItemToggler::create(off, on, this, menu_selector(DecoPopup::onTab));
            toggler->setTag(i);
            toggler->setPosition({kWidth / 2.f + (i - 1) * 134.f, 278.f});
            menu->addChild(toggler);
            m_tabButtons[i] = toggler;
        }
    }

    void DecoPopup::buildStyleTab() {
        auto* node = makeTabNode(m_root);
        m_tabNodes[0] = node;
        auto* menu = makeMenu(node);

        for (int i = 0; i < kStyleCount; ++i) {
            auto const& preset = kPresets[i];
            int col = i % 2;
            int row = i / 2;

            auto* toggler = CCMenuItemToggler::create(
                makeStyleSprite(preset, false),
                makeStyleSprite(preset, true),
                this, menu_selector(DecoPopup::onStyle)
            );
            toggler->setTag(i);
            toggler->setPosition({kWidth / 2.f + (col == 0 ? -100.f : 100.f), 237.f - row * 42.f});
            menu->addChild(toggler);
            m_styleButtons[i] = toggler;
        }

        m_descNode = CCNode::create();
        m_descNode->setPosition({0.f, 0.f});
        node->addChild(m_descNode);

        this->selectStyle(m_selectedStyle);
    }

    void DecoPopup::selectStyle(StyleId style) {
        m_selectedStyle = style;
        for (int i = 0; i < kStyleCount; ++i) {
            if (m_styleButtons[i]) {
                m_styleButtons[i]->toggle(i == static_cast<int>(style));
            }
        }
        this->refreshDescription();
    }

    void DecoPopup::refreshDescription() {
        if (!m_descNode) {
            return;
        }
        m_descNode->removeAllChildren();

        auto const& preset = getPreset(m_selectedStyle);
        float cx = kWidth / 2.f;

        auto* title = CCLabelBMFont::create(preset.displayName, "goldFont.fnt");
        title->setScale(0.5f);
        title->limitLabelWidth(360.f, 0.5f, 0.3f);
        title->setPosition({cx, 124.f});
        m_descNode->addChild(title);

        float y = 106.f;
        for (auto const& line : wrapText(preset.description, 90)) {
            m_descNode->addChild(makeLabel(
                line, "chatFont.fnt", 0.5f, 380.f, {0.5f, 0.5f}, {cx, y}, ccc3(200, 200, 200)
            ));
            y -= 13.f;
        }

        auto mood = fmt::format("Mood: {}  |  FX: {}", preset.atmosphere.mood, preset.atmosphere.particleHint);
        m_descNode->addChild(makeLabel(
            mood, "chatFont.fnt", 0.45f, 380.f, {0.5f, 0.5f}, {cx, y - 4.f}, ccc3(130, 200, 255)
        ));
    }
void DecoPopup::buildAtmosphereTab() {
        auto* node = makeTabNode(m_root);
        m_tabNodes[1] = node;
        auto* menu = makeMenu(node);

        double bpm = Mod::get()->getSavedValue<double>("bpm", 140.0);
        double offset = Mod::get()->getSavedValue<double>("offset", 0.0);

        node->addChild(makeLabel("Song BPM", "bigFont.fnt", 0.35f, 70.f, {0.f, 0.5f}, {34.f, 236.f}));

        m_bpmInput = TextInput::create(70.f, "140", "bigFont.fnt");
        m_bpmInput->setCommonFilter(CommonFilter::Float);
        m_bpmInput->setMaxCharCount(7);
        m_bpmInput->setString(numberToString(bpm, 0));
        m_bpmInput->setPosition({128.f, 236.f});
        node->addChild(m_bpmInput);

        node->addChild(makeLabel("Start Offset (sec)", "bigFont.fnt", 0.35f, 130.f, {0.f, 0.5f}, {190.f, 236.f}));

        m_offsetInput = TextInput::create(70.f, "0.0", "bigFont.fnt");
        m_offsetInput->setCommonFilter(CommonFilter::Float);
        m_offsetInput->setMaxCharCount(7);
        m_offsetInput->setString(numberToString(offset, 1));
        m_offsetInput->setPosition({358.f, 236.f});
        node->addChild(m_offsetInput);

        for (int i = 0; i < kOptionCount; ++i) {
            float y = 194.f - i * 28.f;

            auto* toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(DecoPopup::onOptionToggled), 0.6f
            );
            toggler->setTag(i);
            toggler->setPosition({46.f, y});
            toggler->toggle(Mod::get()->getSavedValue<bool>(kOptions[i].saveKey, true));
            menu->addChild(toggler);
            m_optionToggles[i] = toggler;

            node->addChild(makeLabel(
                kOptions[i].name, "bigFont.fnt", 0.4f, 320.f, {0.f, 0.5f}, {68.f, y + 6.f}
            ));
            node->addChild(makeLabel(
                kOptions[i].description, "chatFont.fnt", 0.42f, 320.f, {0.f, 0.5f}, {68.f, y - 7.f}, ccc3(170, 170, 170)
            ));
        }
    }

    void DecoPopup::onOptionToggled(CCObject*) {}

    void DecoPopup::buildGuideTab() {
        auto* node = makeTabNode(m_root);
        m_tabNodes[2] = node;

        constexpr float kScrollW = 376.f;
        constexpr float kScrollH = 180.f;
        constexpr float kTextW = kScrollW - 20.f;

        struct Block {
            bool heading;
            std::string text;
        };

        std::vector<Block> blocks = {
            {true, "1. Prepare your layout"},
            {false, "Build the level with standard blocks, slabs, spikes and slopes. Keep orbs, pads, portals and triggers exactly where you want them. The mod only reads your gameplay objects and never moves or deletes them."},
            {false, "Leave surfaces exposed: block tops receive snow, crystals and spikes, and ceilings receive icicles and stalactites."},
            {true, "2. Choose a style"},
            {false, "Pick one of the six presets on the first tab. Open Atmosphere & Sync to set your song BPM, start offset and which layers to add. Then press Decorate Level."},
            {true, "3. Color channels"},
            {false, "The mod writes its palette to its own reserved channels, so the colors you already use in Col 1 - Col 8 are never overwritten:"},
        };

        for (int i = 0; i < kSlotCount; ++i) {
            blocks.push_back({false, fmt::format(
                "- Col {}  {}: {}",
                channelFor(static_cast<Slot>(i)), kSlotInfo[i].name, kSlotInfo[i].role
            )});
        }

        blocks.push_back({false, "Background, ground, ground 2 and line colors are also set to match the style when Apply Atmosphere is on in the mod settings."});
        blocks.push_back({true, "4. Undo"});
        blocks.push_back({false, "Press Ctrl+Z (Cmd+Z on Mac) or the editor's Undo arrow to remove what the last pass added."});
        blocks.push_back({false, "Color channel and atmosphere changes are not tracked by the editor's Undo. Run the pass again with another style to overwrite them, or restore your colors by hand."});
        blocks.push_back({true, "Tips"});
        blocks.push_back({false, "Save a copy of your level before a big pass."});
        blocks.push_back({false, "Set a fixed Random Seed in the mod settings for repeatable results, and lower Decoration Density for a lighter pass."});

        struct Row {
            CCLabelBMFont* label;
            float gapBefore;
            float height;
        };
        std::vector<Row> rows;

        for (auto const& block : blocks) {
            if (block.heading) {
                auto* label = CCLabelBMFont::create(block.text.c_str(), "goldFont.fnt");
                label->setScale(0.5f);
                label->setAnchorPoint({0.f, 1.f});
                rows.push_back({label, 10.f, 22.f});
            }
            else {
                bool first = true;
                for (auto const& line : wrapText(block.text, 66)) {
                    auto* label = CCLabelBMFont::create(line.c_str(), "chatFont.fnt");
                    label->setAnchorPoint({0.f, 1.f});
                    label->setScale(0.55f);
                    label->limitLabelWidth(kTextW, 0.55f, 0.3f);
                    rows.push_back({label, first ? 2.f : 0.f, 13.f});
                    first = false;
                }
            }
        }
        if (!rows.empty()) {
            rows.front().gapBefore = 0.f;
        }

        float total = 16.f;
        for (auto const& r : rows) {
            total += r.gapBefore + r.height;
        }
        float contentH = std::max(total, kScrollH);

        m_guideScroll = ScrollLayer::create({kScrollW, kScrollH});
        m_guideScroll->setPosition({(kWidth - kScrollW) / 2.f - 4.f, kPanelCenterY - kScrollH / 2.f});
        m_guideScroll->m_contentLayer->setContentSize({kScrollW, contentH});

        float y = contentH - 8.f;
        for (auto const& r : rows) {
            y -= r.gapBefore;
            r.label->setPosition({10.f, y});
            m_guideScroll->m_contentLayer->addChild(r.label);
            y -= r.height;
        }
        m_guideScroll->moveToTop();
        node->addChild(m_guideScroll);

        auto* bar = Scrollbar::create(m_guideScroll);
        bar->setPosition({kWidth / 2.f + kPanelW / 2.f - 10.f, kPanelCenterY});
        node->addChild(bar);
    }

    void DecoPopup::buildDecorateButton() {
        auto* menu = makeMenu(m_root);

        auto* spr = ButtonSprite::create("Decorate Level", 220, true, "goldFont.fnt", "GJ_button_01.png", 38.f, 0.85f);
        m_decorateButton = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DecoPopup::onDecorate));
        m_decorateButton->setID("decorate-level-button"_spr);
        m_decorateButton->setPosition({kWidth / 2.f, 38.f});
        menu->addChild(m_decorateButton);
    }

    void DecoPopup::onTab(CCObject* sender) {
        int index = static_cast<CCNode*>(sender)->getTag();
        if (index < 0 || index >= kTabCount) {
            index = 0;
        }
        this->selectTab(static_cast<Tab>(index));
    }

    void DecoPopup::selectTab(Tab tab) {
        m_activeTab = tab;
        for (int i = 0; i < kTabCount; ++i) {
            bool active = (i == static_cast<int>(tab));
            if (m_tabNodes[i]) {
                m_tabNodes[i]->setVisible(active);
            }
            if (m_tabButtons[i]) {
                m_tabButtons[i]->toggle(active);
            }
        }

        bool atmosphere = (tab == Tab::Atmosphere);
        if (m_bpmInput) {
            m_bpmInput->setEnabled(atmosphere);
        }
        if (m_offsetInput) {
            m_offsetInput->setEnabled(atmosphere);
        }
        if (m_guideScroll) {
            m_guideScroll->setTouchEnabled(tab == Tab::Guide);
        }
    }

    void DecoPopup::onStyle(CCObject* sender) {
        int index = static_cast<CCNode*>(sender)->getTag();
        if (index < 0 || index >= kStyleCount) {
            index = 0;
        }
        this->selectStyle(static_cast<StyleId>(index));
    }

    void DecoPopup::saveState() {
        auto* mod = Mod::get();
        mod->setSavedValue<int>("last-style", static_cast<int>(m_selectedStyle));

        double value = 0.0;
        if (m_bpmInput && parseNumber(m_bpmInput->getString(), value) && value >= 20.0 && value <= 600.0) {
            mod->setSavedValue<double>("bpm", value);
        }
        if (m_offsetInput && parseNumber(m_offsetInput->getString(), value) && value >= 0.0 && value <= 3600.0) {
            mod->setSavedValue<double>("offset", value);
        }
        for (int i = 0; i < kOptionCount; ++i) {
            if (m_optionToggles[i]) {
                mod->setSavedValue<bool>(kOptions[i].saveKey, m_optionToggles[i]->isToggled());
            }
        }
    }

    void DecoPopup::onClose(CCObject* sender) {
        this->saveState();
        Popup<>::onClose(sender);
    }

    void DecoPopup::onDecorate(CCObject*) {
        double bpm = 0.0;
        if (!parseNumber(m_bpmInput->getString(), bpm) || bpm < 20.0 || bpm > 600.0) {
            this->selectTab(Tab::Atmosphere);
            FLAlertLayer::create("Invalid BPM", "Enter a song BPM between 20 and 600.", "OK")->show();
            return;
        }

        double offset = 0.0;
        if (!parseNumber(m_offsetInput->getString(), offset) || offset < 0.0 || offset > 3600.0) {
            this->selectTab(Tab::Atmosphere);
            FLAlertLayer::create("Invalid Start Offset", "Enter a start offset between 0 and 3600 seconds.", "OK")->show();
            return;
        }

        auto* editor = LevelEditorLayer::get();
        if (!editor) {
            FLAlertLayer::create("No Editor Open", "Open a level in the editor first, then press Decorate Level.", "OK")->show();
            return;
        }

        DecoOptions options;
        options.style = m_selectedStyle;
        options.bpm = bpm;
        options.startOffsetSec = offset;
        options.blockVariety = m_optionToggles[0]->isToggled();
        options.semiBackgrounds = m_optionToggles.at(1)->isToggled();
        options.safeZoneAirDeco = m_optionToggles.at(2)->isToggled();
        options.cameraVignette = m_optionToggles.at(3)->isToggled();
        options.beatPulses = m_optionToggles.at(4)->isToggled();

        this->saveState();

        auto result = StyleEngine::applyStyle(editor, options);
        auto const& preset = getPreset(m_selectedStyle);

        if (result.success) {
            std::string message = result.message.empty()
                ? fmt::format("{}: added {} objects", preset.displayName, result.objectsCreated)
                : result.message;
            Notification::create(message, NotificationIcon::Success)->show();
            this->onClose(nullptr);
        }
        else {
            std::string message = result.message.empty() ? std::string("Something went wrong while decorating.") : result.message;
            FLAlertLayer::create("Decoration Failed", message, "OK")->show();
        }
    }

} // namespace adm
