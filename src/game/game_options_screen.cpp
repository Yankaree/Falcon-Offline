#include "falcon/game/game_options_screen.hpp"

#include "falcon/game/game_rules.hpp"
#include "falcon/util/text_util.hpp"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace falcon {

std::unique_ptr<CycleButton> GameOptionsScreen::optionToggle(const std::string& captionKey, bool GameOptions::*field,
                                                             const std::string& tooltipKey, int width) {
    auto button = makeToggle(captionKey, services_.options.*field, width,
                             [this, field](bool on) { services_.options.*field = on; });
    if (!tooltipKey.empty()) button->tooltip = text(tooltipKey);
    return button;
}

std::unique_ptr<SliderWidget> GameOptionsScreen::percentSlider(const std::string& captionKey, double GameOptions::*field,
                                                               const std::string& tooltipKey, bool zeroIsOff, int width) {
    auto slider = makeSlider(
        services_.options.*field, width,
        [this, captionKey, zeroIsOff](double v) {
            return zeroIsOff ? percentOrOffLabel(captionKey, v) : percentLabel(captionKey, v);
        },
        [this, field](double v) { services_.options.*field = v; });
    if (!tooltipKey.empty()) slider->tooltip = text(tooltipKey);
    return slider;
}

std::unique_ptr<CycleButton> GameOptionsScreen::makeNarratorButton() {
    auto button = makeChoice("options.narrator", {"options.narrator.notavailable"}, 0, kSmallWidth, nullptr);
    button->active = false;
    return button;
}

void GameOptionsScreen::addGameRuleRows(const std::function<std::string(const std::string&)>& get,
                                        const std::function<void(const std::string&, const std::string&)>& set) {
    std::vector<std::unique_ptr<Widget>> widgets;
    for (const auto& [rule, fallback] : defaultGameRules()) {
        const std::string label = prettyName(rule);
        const std::string defaults = formatLanguageString(text("editGamerule.default"), {fallback});
        if (fallback == "true" || fallback == "false") {
            auto toggle = makeToggle(label, get(rule) == "true", kSmallWidth, [rule, set](bool on) { set(rule, on ? "true" : "false"); });
            toggle->tooltip = defaults;
            widgets.push_back(std::move(toggle));
        } else {
            const int value = std::atoi(get(rule).c_str()), base = std::atoi(fallback.c_str());
            const int min = rule == "fire_spread_radius_around_player" ? -1 : 0, max = std::max({100, base * 2, value});
            auto slider = makeIntSlider(min, max, std::clamp(value, min, max), kSmallWidth, [label](int n) { return label + ": " + std::to_string(n); },
                                        [rule, set](int n) { set(rule, std::to_string(n)); });
            slider->tooltip = defaults;
            widgets.push_back(std::move(slider));
        }
    }
    for (std::size_t i = 0; i < widgets.size(); i += 2) {
        std::unique_ptr<Widget> second;
        if (i + 1 < widgets.size()) second = std::move(widgets[i + 1]);
        addPair(std::move(widgets[i]), std::move(second));
    }
}

}  // namespace falcon
