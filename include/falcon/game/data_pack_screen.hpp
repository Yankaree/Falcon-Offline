#pragma once

#include "falcon/game/screen_services.hpp"
#include "falcon/ui/scroll_list.hpp"
#include "falcon/ui/screen.hpp"
#include "falcon/world/data_packs.hpp"

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace falcon {

// "Data Packs" (the More tab of Create New World): the game's own pack selection screen, the left list what can be turned on
// and the right list what is on, in the order it is laid over the game's data - a later pack wins. A pack moves when its
// icon is clicked: the left half of a chosen pack's icon takes it out, the right half moves it up (top) or down (bottom).
// Done keeps the choice; Open Pack Folder shows the folder packs are droppped into.
class DataPackScreen : public Screen {
public:
    // `chosen` is the world's list of pack ids, in order, without the game's own data ("vanilla"): the screen edits it as it
    // goes and leaves it as the player made it. `onDone` is called when Done is pressed, after the list is written.
    DataPackScreen(ScreenNavigator& navigator, ScreenServices& services, std::vector<std::string>& chosen,
                   std::function<void()> onDone = nullptr);

    void render(GuiGraphics& graphics, int mouseX, int mouseY, const FrameTime& time) override;
    bool mouseClicked(double x, double y, int button) override;

    [[nodiscard]] const Language& language() const { return services_.language; }
    // (Screen::font() is protected, and a row is not a screen: it draws with this.)
    [[nodiscard]] const Font& rowFont() const { return font(); }
    [[nodiscard]] const DataPack* find(const std::string& id) const;
    [[nodiscard]] const Texture2D& iconTexture(const DataPack& pack, GuiGraphics& graphics);
    // What a row's icon click asks for; done at the start of the next frame, so the lists are never rebuilt under a click.
    enum class Action { Select, Unselect, MoveUp, MoveDown };
    void request(Action action, const std::string& id);
    [[nodiscard]] const std::vector<std::string>& available() const { return available_; }
    [[nodiscard]] const std::vector<std::string>& chosen() const { return chosen_; }

protected:
    void init() override;

private:
    struct Pending {
        Action action;
        std::string id;
    };
    void applyPending();
    void populate();
    [[nodiscard]] bool matchesFilter(const DataPack& pack) const;

    ScreenServices& services_;
    std::vector<std::string>& chosen_;
    std::function<void()> onDone_;
    std::vector<DataPack> all_;      // everything that can be used with this world, the game's own data first
    std::vector<std::string> available_;  // the ids not on, in the order they are shown
    std::vector<Pending> pending_;
    std::string filter_;                 // lower case
    std::string focusId_;                // the pack moved last: its row keeps the focus
    bool needsPopulate_ = true;
    std::map<std::string, Texture2D> icons_;

    ScrollList* availableList_ = nullptr;
    ScrollList* chosenList_ = nullptr;
};

}  // namespace falcon