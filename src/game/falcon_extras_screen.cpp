#include "falcon/game/falcon_extras_screen.hpp"

#include "falcon/util/text_util.hpp"

#include <algorithm>

namespace falcon {
namespace {

constexpr int kTitleY = 15;
constexpr int kRowY = 50;
constexpr int kHintRowY = 74;
constexpr int kFooterHeight = 33;
constexpr int kDoneWidth = 200;
constexpr int kDoneHeight = 20;
// The key ("key.zoom") this screen binds. It is one of the game's mappings (with Falcon as its own heading in Key
// Binds), so it is saved in falcon_options.txt with the others, as key_key.zoom:...
constexpr const char* kZoomMapping = "key.zoom";

// The row starts where a Key Binds row starts, so the name and the button sit where they do on that screen.
int rowLeft(int width) { return std::max(4, (width - kKeyBindsRowWidth) / 2); }

}  // namespace

FalconExtrasScreen::FalconExtrasScreen(ScreenNavigator& navigator, ScreenServices& services) : Screen(navigator), services_(services) {}

void FalconExtrasScreen::init() {
    const std::string title = "Falcon Extras";
    addCenteredLabel(title, width_ / 2, kTitleY);
    const int rowX = rowLeft(width_);
    addLabel("Zoom Keybind", rowX + kKeyNameOffset, kRowY + 6);
    keyButton_ = &addWidget<KeyButton>();
    keyButton_->x = rowX + kKeyButtonOffset;
    keyButton_->y = kRowY;
    keyButton_->tooltip = "Hold to zoom. The wheel zooms further or back (2x to 10x).";
    keyButton_->onPress = [this] { waiting_ = true; };
    addLabel("Hold it to zoom; the wheel zooms further or back.", rowX + kKeyNameOffset, kHintRowY);
    addLabel("Far LODs in the view are drawn as real chunks, like a spyglass.", rowX + kKeyNameOffset, kHintRowY + 12);
    addButton(text("gui.done"), {(width_ - kDoneWidth) / 2, height_ - kFooterHeight + 7, kDoneWidth, kDoneHeight},
              [this] { onClose(); });
}

void FalconExtrasScreen::render(GuiGraphics& graphics, int mouseX, int mouseY, const FrameTime& time) {
    if (keyButton_ != nullptr) {
        keyButton_->pieces = keyButtonLabel(keyDisplayName(bindings().key(keyMappingIndex(kZoomMapping)), services_.language), false, waiting_);
    }
    ui().drawBackdrop(graphics, width_, height_, time.deltaTicks);
    Screen::render(graphics, mouseX, mouseY, time);
}

bool FalconExtrasScreen::mouseClicked(double x, double y, int button) {
    if (waiting_) {  // any mouse press, anywhere, becomes the new binding (as on the Key Binds screen)
        bindings().set(keyMappingIndex(kZoomMapping), KeyId::mouse(button));
        waiting_ = false;
        return true;
    }
    return Screen::mouseClicked(x, y, button);
}

bool FalconExtrasScreen::keyPressed(int key, int mods) {
    constexpr int kEscape = 256;
    if (waiting_) {
        if (key == kEscape) {
            bindings().set(keyMappingIndex(kZoomMapping), KeyId::unbound());  // unbinds; the screen stays open
        } else if (KeyId::isBindableKey(key)) {
            bindings().set(keyMappingIndex(kZoomMapping), KeyId::keyboard(key));
        } else {
            return true;  // a key GLFW cannot name: keep waiting
        }
        waiting_ = false;
        return true;
    }
    return Screen::keyPressed(key, mods);
}

}  // namespace falcon