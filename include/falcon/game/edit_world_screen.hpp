#pragma once

#include "falcon/game/screen_services.hpp"
#include "falcon/ui/screen.hpp"
#include "falcon/util/text_util.hpp"

#include <filesystem>
#include <functional>
#include <string>

namespace falcon {

// "Edit World" (the Edit button of the Singleplayer list): the world's name, a Saved button that renames it, and the
// game's other Edit World buttons. Reset Icon removes the world's picture; Open World Folder shows the folder. Backup,
// Backup Folder and Optimize World are the game's own tools for its region files, which this client does not have, so
// they are shown padlocked rather than run.
//
// Save is the game's LevelStorageAccess.renameLevel: the name is written into level.dat and, when it makes a different
// folder, the folder is renamed too (refused if that folder is taken, as the game refuses it). Enter in the name box saves.
class EditWorldScreen : public Screen {
public:
    // Called after the world was saved (its folder may have a new name) so the list can read the world again.
    using Saved = std::function<void(const std::string& folder)>;
    EditWorldScreen(ScreenNavigator& navigator, ScreenServices& services, std::string folder, Saved onSaved);

    void render(GuiGraphics& graphics, int mouseX, int mouseY, const FrameTime& time) override;
    bool keyPressed(int key, int mods) override;

protected:
    void init() override;

private:
    void save();
    [[nodiscard]] std::filesystem::path worldDir() const { return services_.gameDir / "saves" / pathFromUtf8(folder_); }

    ScreenServices& services_;
    std::string folder_;
    Saved onSaved_;
    EditBox* nameEdit_ = nullptr;
    Button* resetButton_ = nullptr;
};

}  // namespace falcon