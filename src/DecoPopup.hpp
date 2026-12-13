#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/TextInput.hpp>

#include <array>

#include "Presets.hpp"

namespace adm {

    class DecoPopup : public geode::Popup {
    public:
        static DecoPopup* create();

    protected:
        enum class Tab : int {
            Styles = 0,
            Atmosphere = 1,
            Guide = 2,
            Updates = 3
        };

        static constexpr int kTabCount = 4;
        static constexpr int kOptionCount = 5;

        cocos2d::CCNode* m_root = nullptr;
        std::array<cocos2d::CCNode*, kTabCount> m_tabNodes{};

        std::array<CCMenuItemToggler*, kTabCount> m_tabButtons{};
        std::array<CCMenuItemToggler*, kStyleCount> m_styleButtons{};
        cocos2d::CCNode* m_descNode = nullptr;

        geode::TextInput* m_bpmInput = nullptr;
        geode::TextInput* m_offsetInput = nullptr;
        std::array<CCMenuItemToggler*, kOptionCount> m_optionToggles{};

        geode::ScrollLayer* m_guideScroll = nullptr;
        geode::ScrollLayer* m_updatesScroll = nullptr;

        CCMenuItemSpriteExtra* m_decorateButton = nullptr;

        StyleId m_selectedStyle = StyleId::SnowGlacial;
        Tab m_activeTab = Tab::Styles;

        bool setup();
        void onClose(cocos2d::CCObject* sender) override;

        void buildTabBar();
        void buildStyleTab();
        void buildAtmosphereTab();
        void buildGuideTab();
        void buildUpdatesTab();
        void buildDecorateButton();

        void selectTab(Tab tab);
        void selectStyle(StyleId style);
        void refreshDescription();
        void saveState();

        void onTab(cocos2d::CCObject* sender);
        void onStyle(cocos2d::CCObject* sender);
        void onOptionToggled(cocos2d::CCObject* sender);
        void onDecorate(cocos2d::CCObject* sender);
    };

} // namespace adm
