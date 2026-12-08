#pragma once

#include "falcon/world/item_stack.hpp"

#include <functional>
#include <vector>

namespace falcon {

class Inventory;
class SimpleContainer;

// The recipe book of a crafting screen (the game's RecipeBookComponent): the recipes the player can make right now with what the inventory holds,
// each one laid out as the grid it fills, and putting one of them into that grid. The inventory's own book fills its 2 x 2 grid; the crafting
// table's fills a 3 x 3 one, so it lists more (the recipes that need it included).
//
// It knows nothing of what is on screen: the screen draws the page it asks for and tells it what was clicked.
class RecipeBook {
public:
    struct Entry {
        std::vector<ItemStack> grid;  // the ingredients as they go into the grid, row by row (an empty cell holds nothing)
        ItemStack result;
    };

    // RecipeBookPage: five buttons across the page, four down.
    static constexpr int kColumns = 5, kRows = 4, kPerPage = kColumns * kRows;

    RecipeBook(int gridWidth, int gridHeight) : gridWidth_(gridWidth), gridHeight_(gridHeight) {}

    [[nodiscard]] bool open() const { return open_; }
    // Opening looks the recipes up again, so what it lists is what the inventory holds now.
    void setOpen(bool open, const Inventory& inventory);
    void toggle(const Inventory& inventory) { setOpen(!open_, inventory); }

    // The recipes this book's grid can make from the inventory, in the game's own order (the shaped ones first), looked up again.
    void refresh(const Inventory& inventory);
    [[nodiscard]] const std::vector<Entry>& entries() const { return entries_; }
    [[nodiscard]] int pageCount() const;
    [[nodiscard]] int page() const { return page_; }
    void scroll(int steps);
    // How many times the recipe can be made with what the inventory holds (0: not any more); the sprite on its button.
    [[nodiscard]] int craftableCount(int index, const Inventory& inventory) const;
    // Puts one of each ingredient into `grid`, taking them out of the inventory; what the grid held goes back. `changed` says the grid moved (the
    // menu works its result out again). False when the inventory no longer holds everything it takes.
    bool place(int index, SimpleContainer& grid, Inventory& inventory, const std::function<void()>& changed) const;

private:
    bool open_ = false;
    int page_ = 0;
    int gridWidth_ = 2, gridHeight_ = 2;  // the crafting grid this book fills
    std::vector<Entry> entries_;
};

}  // namespace falcon
