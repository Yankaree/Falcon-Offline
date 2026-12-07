#pragma once

#include "falcon/game/key_binds_screen.hpp"
#include "falcon/game/screen_services.hpp"
#include "falcon/ui/screen.hpp"

namespace falcon {

// Options > "Falcon Extras": the settings this client adds to the game (it takes the place of Credits & Attribution).
// One so far: the zoom key. Unbound until the player picks one; held, the view narrows (the wheel zooms further or back,
// 2x to 10x), and the LODs in the view are made into real chunks the way a spyglass does.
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

protected:
    void init() override;

private:
    KeyBindings& bindings() const { return services_.options.keyBindings; }

    ScreenServices& services_;
    bool waiting_ = false;  // the zoom key button is waiting for the player's key
    KeyButton* keyButton_ = nullptr;
};

}  // namespace falcon