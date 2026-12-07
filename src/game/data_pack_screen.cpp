#include "falcon/game/data_pack_screen.hpp"

#include "falcon/game/menu_background.hpp"
#include "falcon/platform/dialog.hpp"
#include "falcon/text/text_layout.hpp"
#include "falcon/util/text_util.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <system_error>

namespace falcon {
namespace {

// PackSelectionScreen's own geometry (it is the game's one pack screen, for resource packs and data packs alike).
constexpr int kListWidth = 200;
constexpr int kHeaderHeight = 49;
constexpr int kFooterHeight = 33;
constexpr int kIconSize = 32;
constexpr int kPackRowHeight = 36;
constexpr int kHeadingHeight = 13;  // (int)(9 * 1.5)
constexpr int kButtonWidth = 150;
constexpr int kButtonHeight = 20;

int javaRound(double v) { return static_cast<int>(std::floor(v + 0.5)); }

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// "Available" / "Selected": centred, bold and underlined.
class HeadingEntry : public ScrollList::Entry {
public:
    explicit HeadingEntry(std::string title) : Entry(kHeadingHeight), title_(std::move(title)) {}

    void render(GuiGraphics& graphics, const Rect& r, int, int, const ScrollList::RowState&) override {
        const int w = graphics.textWidth(title_, /*bold=*/true);
        graphics.text(title_, static_cast<float>(r.x + r.width / 2 - w / 2),
                      static_cast<float>(r.y + kHeadingHeight / 2 - Font::kLineHeight / 2), 0xFFFFFFFFu,
                      /*shadow=*/true, /*underline=*/true, /*bold=*/true);
    }

private:
    std::string title_;
};

// One pack: its picture, its name and what it says about itself, and the move arrows over the picture while it is hovered.
class DataPackEntry : public ScrollList::Entry {
public:
    DataPackEntry(DataPackScreen& screen, const DataPack& pack, bool chosen)
        : Entry(kPackRowHeight), screen_(screen), pack_(pack), chosen_(chosen) {}

    void render(GuiGraphics& graphics, const Rect& r, int mouseX, int mouseY, const ScrollList::RowState& state) override {
        const int cx = r.x + 2;
        const int cy = r.y + 2;
        if (!pack_.valid) graphics.fill(cx - 1, cy - 1, cx + (r.width - 4) + 1, cy + kIconSize + 1, 0xFF770000u);
        graphics.blit(screen_.iconTexture(pack_, graphics), cx, cy, 0.0f, 0.0f, kIconSize, kIconSize, kIconSize, kIconSize);

        std::string description = pack_.description;
        if (!pack_.valid) description = pack_.error;
        std::uint32_t colour = pack_.valid ? 0xFFAAAAAAu : 0xFFFF5555u;

        if (state.hovered || (state.selected && state.listFocused)) {
            graphics.fill(cx, cy, cx + kIconSize, cy + kIconSize, 0xA0909090u);
            const double lx = mouseX - cx;
            const double ly = mouseY - cy;
            const bool onIcon = lx >= 0 && lx < kIconSize && ly >= 0 && ly < kIconSize;
            if (!chosen_) {
                graphics.blitSprite(onIcon ? "transferable_list/select_highlighted" : "transferable_list/select", cx, cy, kIconSize, kIconSize);
                if (onIcon) graphics.requestCursor(CursorType::PointingHand);
            } else {
                const bool hotLeft = onIcon && lx < 16;
                graphics.blitSprite(hotLeft ? "transferable_list/unselect_highlighted" : "transferable_list/unselect", cx, cy, kIconSize, kIconSize);
                if (hotLeft) graphics.requestCursor(CursorType::PointingHand);
                const bool hotUp = onIcon && lx >= 16 && ly < 16;
                graphics.blitSprite(hotUp ? "transferable_list/move_up_highlighted" : "transferable_list/move_up", cx, cy, kIconSize, kIconSize);
                if (hotUp) graphics.requestCursor(CursorType::PointingHand);
                const bool hotDown = onIcon && lx >= 16 && ly >= 16;
                graphics.blitSprite(hotDown ? "transferable_list/move_down_highlighted" : "transferable_list/move_down", cx, cy, kIconSize, kIconSize);
                if (hotDown) graphics.requestCursor(CursorType::PointingHand);
            }
        }

        const Font& font = screen_.rowFont();
        const int textX = cx + kIconSize + 2;
        const int maxWidth = r.width - 39;
        graphics.text(ellipsize(font, pack_.name, maxWidth), static_cast<float>(textX), static_cast<float>(cy + 1), 0xFFFFFFFFu);
        std::vector<std::string> lines = wrapText(font, description, maxWidth);
        if (lines.size() > 2) {
            lines[1] = ellipsize(font, lines[1] + " " + lines[2], maxWidth);
            lines.resize(2);
        }
        for (std::size_t i = 0; i < lines.size(); ++i) {
            graphics.text(lines[i], static_cast<float>(textX), static_cast<float>(cy + 12 + static_cast<int>(i) * Font::kLineHeight), colour);
        }
    }

    ScrollList::ClickOutcome mouseClicked(const Rect& r, double px, double py, int button) override {
        if (button != 0 || !pack_.valid) return {};
        const double lx = px - (r.x + 2);
        const double ly = py - (r.y + 2);
        if (lx < 0 || lx >= kIconSize || ly < 0 || ly >= kIconSize) return {};  // anywhere else just selects the row
        using Action = DataPackScreen::Action;
        if (!chosen_) {
            screen_.request(Action::Select, pack_.id);
        } else if (lx < 16) {
            screen_.request(Action::Unselect, pack_.id);
        } else {
            screen_.request(ly < 16 ? Action::MoveUp : Action::MoveDown, pack_.id);
        }
        return {true, /*clickSound=*/false};  // the pack arrows are silent
    }

private:
    DataPackScreen& screen_;
    const DataPack& pack_;
    bool chosen_;
};

}  // namespace

DataPackScreen::DataPackScreen(ScreenNavigator& navigator, ScreenServices& services, std::vector<std::string>& chosen,
                               std::function<void()> onDone)
    : Screen(navigator), services_(services), chosen_(chosen), onDone_(std::move(onDone)),
      all_(findDataPacks(services.gameDir, services.gameDir)) {  // (a new world has no folder of its own yet)
    for (const DataPack& pack : all_) {
        if (pack.builtin) continue;  // the game's own data is always on and is not a row
        if (std::find(chosen_.begin(), chosen_.end(), pack.id) == chosen_.end()) available_.push_back(pack.id);
    }
    // A pack the world remembers but that is not there any more (its file was deleted) is dropped from the list.
    chosen_.erase(std::remove_if(chosen_.begin(), chosen_.end(), [this](const std::string& id) { return find(id) == nullptr; }), chosen_.end());
}

const DataPack* DataPackScreen::find(const std::string& id) const {
    const auto it = std::find_if(all_.begin(), all_.end(), [&id](const DataPack& pack) { return pack.id == id; });
    return it == all_.end() ? nullptr : &*it;
}

const Texture2D& DataPackScreen::iconTexture(const DataPack& pack, GuiGraphics& graphics) {
    if (pack.icon && !pack.icon->empty()) {
        auto it = icons_.find(pack.id);
        if (it == icons_.end()) it = icons_.emplace(pack.id, Texture2D(*pack.icon, FilterMode::Nearest)).first;
        return it->second;
    }
    return graphics.textures().get("misc/unknown_pack.png");
}

bool DataPackScreen::matchesFilter(const DataPack& pack) const {
    if (filter_.empty()) return true;
    return lower(pack.id).find(filter_) != std::string::npos || lower(pack.name).find(filter_) != std::string::npos ||
           lower(pack.description).find(filter_) != std::string::npos;
}

void DataPackScreen::request(Action action, const std::string& id) { pending_.push_back({action, id}); }

void DataPackScreen::applyPending() {
    for (const Pending& p : pending_) {
        auto inAvailable = std::find(available_.begin(), available_.end(), p.id);
        auto inChosen = std::find(chosen_.begin(), chosen_.end(), p.id);
        switch (p.action) {
            case Action::Select:
                if (inAvailable != available_.end()) {
                    available_.erase(inAvailable);
                    chosen_.push_back(p.id);
                }
                break;
            case Action::Unselect:
                if (inChosen != chosen_.end()) {
                    chosen_.erase(inChosen);
                    available_.push_back(p.id);
                }
                break;
            case Action::MoveUp:
                if (inChosen != chosen_.end() && inChosen != chosen_.begin()) std::iter_swap(inChosen, inChosen - 1);
                break;
            case Action::MoveDown:
                if (inChosen != chosen_.end() && inChosen + 1 != chosen_.end()) std::iter_swap(inChosen, inChosen + 1);
                break;
        }
        focusId_ = p.id;
    }
    if (!pending_.empty()) needsPopulate_ = true;
    pending_.clear();
}

void DataPackScreen::populate() {
    if (availableList_ == nullptr || chosenList_ == nullptr) return;
    int focusAvailable = -1;
    int focusChosen = -1;
    const auto fill = [&](ScrollList& list, const std::vector<std::string>& ids, const char* titleKey, bool chosen, int& focusIndex) {
        list.clearEntries();
        list.addEntry<HeadingEntry>(text(titleKey));
        for (const std::string& id : ids) {
            const DataPack* pack = find(id);
            if (pack == nullptr || !matchesFilter(*pack)) continue;
            if (id == focusId_) focusIndex = static_cast<int>(list.entryCount());
            list.addEntry<DataPackEntry>(*this, *pack, chosen);
        }
    };
    fill(*availableList_, available_, "pack.available.title", false, focusAvailable);
    fill(*chosenList_, chosen_, "pack.selected.title", true, focusChosen);
    if (focusChosen >= 0) {
        chosenList_->setSelectedIndex(focusChosen);
        setFocus(chosenList_);
    } else if (focusAvailable >= 0) {
        availableList_->setSelectedIndex(focusAvailable);
        setFocus(availableList_);
    }
    focusId_.clear();
    needsPopulate_ = false;
}

void DataPackScreen::init() {
    const std::string title = text("dataPack.title");
    const std::string hint = text("pack.dropInfo");
    const int blockW = std::max({font().width(title), font().width(hint), kListWidth});
    const int blockY = javaRound((kHeaderHeight - (9 + 4 + 9 + 4 + 15)) / 2.0);

    addCenteredLabel(title, width_ / 2, blockY);
    addCenteredLabel(hint, width_ / 2, blockY + 9 + 4, 0xAAAAAAu);
    auto& search = addEditBox({layout::centeredX(width_, blockW) + (blockW - kListWidth) / 2, blockY + 9 + 4 + 9 + 4, kListWidth, 15},
                              text("gui.packSelection.search"));
    search.setText(filter_);
    search.onChange = [this](const std::string& value) {
        filter_ = lower(value);
        needsPopulate_ = true;
    };

    const int listHeight = height_ - kHeaderHeight - kFooterHeight;
    availableList_ = &addWidget<ScrollList>(width_ / 2 - 15 - kListWidth, kHeaderHeight, kListWidth, listHeight, kPackRowHeight,
                                            /*rowWidth=*/0, ScrollList::ScrollbarPlacement::InsideRight,
                                            /*shrinkRowsWhenScrollable=*/true, /*selectable=*/true);
    chosenList_ = &addWidget<ScrollList>(width_ / 2 + 15, kHeaderHeight, kListWidth, listHeight, kPackRowHeight, 0,
                                         ScrollList::ScrollbarPlacement::InsideRight, true, true);

    const int footerY = height_ - kFooterHeight + javaRound((kFooterHeight - kButtonHeight) / 2.0);
    const auto footer = layout::centeredRow(width_, footerY, {kButtonWidth, kButtonWidth}, 8, kButtonHeight);
    addButton(text("pack.openFolder"), footer[0], [this] {
        const std::filesystem::path dir = services_.gameDir / "datapacks";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        openFolderInFileManager(utf8FromPath(dir));
    });
    addButton(text("gui.done"), footer[1], [this] {
        if (onDone_) onDone_();
        onClose();
    });

    setFocus(&search);
    needsPopulate_ = true;
}

bool DataPackScreen::mouseClicked(double x, double y, int button) {
    applyPending();
    if (needsPopulate_) populate();
    return Screen::mouseClicked(x, y, button);
}

void DataPackScreen::render(GuiGraphics& graphics, int mouseX, int mouseY, const FrameTime& time) {
    ui().drawBackdrop(graphics, width_, height_, time.deltaTicks);
    applyPending();
    if (needsPopulate_) populate();
    Screen::render(graphics, mouseX, mouseY, time);
}

}  // namespace falcon