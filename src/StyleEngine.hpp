#pragma once

#include <Geode/Geode.hpp>
#include <string>

#include "Presets.hpp"

namespace adm {

    struct DecoOptions {
        StyleId style = StyleId::Artemis13;
        double bpm = 140.0;
        double startOffsetSec = 0.0;
        bool blockVariety = true;
        bool semiBackgrounds = true;
        bool safeZoneAirDeco = true;
        bool cameraVignette = true;
        bool beatPulses = true;
    };

    struct ApplyResult {
        bool success = false;
        int objectsCreated = 0;
        std::string message;
    };

    class StyleEngine {
    public:
        static ApplyResult applyStyle(LevelEditorLayer* editor, DecoOptions const& options);
    };

} // namespace adm

