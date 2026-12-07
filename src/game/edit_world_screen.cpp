#include "falcon/game/edit_world_screen.hpp"

#include "falcon/platform/dialog.hpp"
#include "falcon/util/log.hpp"
#include "falcon/util/text_util.hpp"
#include "falcon/world/level_info.hpp"
#include "falcon/world/new_world.hpp"

#include <filesystem>
#include <string>

namespace falcon {
namespace {

namespace fs = std::filesystem;

constexpr int kColumnWidth = 200;
constexpr int kButtonHeight = 20;
constexpr int kSpacing = 5;   // EditWorldScreen's LinearLayout.vertical().spacing(5)
constexpr int kRowSpacing = 4;  // the Save/Cancel LinearLayout.horizontal().spacing(4)
constexpr int kKeyEnter = 257;
constexpr int kKeypadEnter = 335;

}  // namespace

EditWorldScreen::EditWorldScreen(ScreenNavigator& navigator, ScreenServices& services, std::string folder, Saved onSaved)
    : Screen(navigator), services_(services), folder_(std::move(folder)), onSaved_(std::move(onSaved)) {}

void EditWorldScreen::init() {
    // The game's own column, one child under the other with 5 between: a 20 tall spacer, the name's label and box, the
    // Save/Cancel pair, then its five buttons and another spacer. The column is centred in the screen.
    const std::string name = [&] {
        const auto info = readLevelInfo(worldDir());
        return info ? info->name : folder_;  // (a damaged level.dat shows the folder's name, as the list does)
    }();
    const int labelHeight = Font::kLineHeight;  // (a StringWidget in the game's layout: one line of text tall)
    const int total = 20 + labelHeight + kButtonHeight + kButtonHeight + 5 * kButtonHeight + 20 + 9 * kSpacing;
    const int x = width_ / 2 - kColumnWidth / 2;
    int y = (height_ - total) / 2 + 20 + kSpacing;

    addLabel(text("selectWorld.enterName"), x, y);
    y += labelHeight + kSpacing;
    nameEdit_ = &addEditBox({x, y, kColumnWidth, kButtonHeight}, text("selectWorld.enterName"));
    nameEdit_->setText(name);
    setFocus(nameEdit_);
    y += kButtonHeight + kSpacing;

    addButton(text("selectWorld.edit.save"), {x, y, 98, kButtonHeight}, [this] { save(); });
    addButton(text("gui.cancel"), {x + 98 + kRowSpacing, y, 98, kButtonHeight}, [this] { onClose(); });
    y += kButtonHeight + kSpacing;

    resetButton_ = &addButton(text("selectWorld.edit.resetIcon"), {x, y, kColumnWidth, kButtonHeight}, [this] {
        std::error_code ec;
        fs::remove(worldDir() / "icon.png", ec);
        if (resetButton_ != nullptr) resetButton_->active = false;
        if (onSaved_) onSaved_(folder_);  // (the list reads the world again without its picture)
    });
    resetButton_->active = fs::exists(worldDir() / "icon.png");  // the game shows it only when there is a picture to reset
    y += kButtonHeight + kSpacing;

    addButton(text("selectWorld.edit.openFolder"), {x, y, kColumnWidth, kButtonHeight}, [this] { openFolderInFileManager(utf8FromPath(worldDir())); });
    y += kButtonHeight + kSpacing;

    // The game's backup and optimisation tools work on its region files; this client keeps its own save file, so they are
    // shown but not offered (the padlock every such button of this client carries).
    addLockedButton(text("selectWorld.edit.backup"), {x, y, kColumnWidth, kButtonHeight});
    y += kButtonHeight + kSpacing;
    addLockedButton(text("selectWorld.edit.backupFolder"), {x, y, kColumnWidth, kButtonHeight});
    y += kButtonHeight + kSpacing;
    addLockedButton(text("selectWorld.edit.optimize"), {x, y, kColumnWidth, kButtonHeight});
}

void EditWorldScreen::save() {
    if (nameEdit_ == nullptr) return;
    std::string newFolder, error;
    if (!renameWorld(services_.gameDir / "saves", folder_, nameEdit_->text(), newFolder, error)) {
        falcon::log::line("the world's name was not saved: %s\n", error.c_str());  // (the game shows a toast and stays here)
        return;
    }
    folder_ = newFolder;
    if (onSaved_) onSaved_(newFolder);
    onClose();
}

bool EditWorldScreen::keyPressed(int key, int mods) {
    // Enter in the name box is Save (EditWorldScreen.keyPressed: a confirmation key while the box is focused).
    if (nameEdit_ != nullptr && nameEdit_->focused && (key == kKeyEnter || key == kKeypadEnter)) {
        save();
        return true;
    }
    return Screen::keyPressed(key, mods);
}

void EditWorldScreen::render(GuiGraphics& graphics, int mouseX, int mouseY, const FrameTime& time) {
    ui().drawBackdrop(graphics, width_, height_, time.deltaTicks);
    const std::string title = text("selectWorld.edit.title");
    graphics.text(title, static_cast<float>(width_ / 2 - graphics.textWidth(title) / 2), 15.0f, kWhite);
    Screen::render(graphics, mouseX, mouseY, time);
}

}  // namespace falcon