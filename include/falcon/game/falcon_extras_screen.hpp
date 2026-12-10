#pragma once

#include "falcon/game/key_binds_screen.hpp"
#include "falcon/game/screen_services.hpp"
#include "falcon/ui/screen.hpp"

namespace falcon {

// Options > "Falcon Extras": the settings and the notes this client adds to the game (it takes the place of Credits & Attribution), as two panels of cards:
//
//  - **Controls** (left): the zoom key (unbound until the player picks one; held, the view narrows, the wheel zooms further or back between 2x and 10x, and the far LODs the
//    view looks at are made into real chunks as a spyglass does), how far that zoom reaches (a slider), and a switch for the LOD line of the debug overlay.
//  - **What This Client Adds** (right): one card an item, each with its own picture and a tooltip that says the rest: the LODs and their quality, the zoom, the C++ rewrite,
//    the mods the client loads, and where worlds and logs are kept.
//
// Every control and every card has a tooltip (the game's own small boxes), so the screen reads without a wall of text.
class FalconExtrasScreen : public Screen {
public:
    FalconExtrasScreen(ScreenNavigator& navigator, ScreenServices& services);

    void render(GuiGraphics& graphics, int mouseX, int mouseY, const FrameTime& time) override;
    // While the key button waits, any mouse button binds it.
    bool mouseClicked(double x, double y, int button) override;
    // While the key button waits, a key binds it and Escape unbinds it (the screen stays open).
    bool keyPressed(int key, int mods) override;
    [[nodiscard]] bool shouldCloseOnEsc() const override { return !waiting_; }
    [[nodiscard]] bool wantsAllKeys() const override { return waiting_; }
    [[nodiscard]] bool bindingKey() const override { return waiting_; }

    // The zoom's reach, as the position of its slider (0..1) and back: 10 to 60 chunks.
    [[nodiscard]] static double reachToSlider(int chunks);
    [[nodiscard]] static int zoomReachFromSlider(double v);

protected:
    void init() override;

private:
    // One card of the right-hand panel: a picture, a name and a line, with the rest in its tooltip.
    struct Card {
        std::string icon;  // a GUI sprite id
        std::string title;
        std::string line;
        std::string tooltip;
        int x = 0, y = 0, w = 0, h = 0;
    };
    KeyBindings& bindings() const { return services_.options.keyBindings; }
    [[nodiscard]] int rightWidth() const;

    ScreenServices& services_;
    bool waiting_ = false;  // the zoom key button is waiting for the player's key
    KeyButton* keyButton_ = nullptr;
    std::vector<Card> cards_;
    int leftX_ = 0, rightX_ = 0, top_ = 0, panelWidth_ = 0, panelBottom_ = 0;
    int controlX_ = 0, rightWidth_ = 0;
};

}  // namespace falcon
