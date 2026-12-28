#pragma once

#include <QKeySequence>
#include <vector>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

struct MenuEntry {
    Action action;  ///< without a label it is a line between groups
    QString keys;   ///< shortcuts, separated by ;
};

struct Menu {
    QString name;
    std::vector<MenuEntry> entries;
};

/// Every menu of docs/interfaces/gui.md, in the same order.
std::vector<Menu> all_menus();

}  // namespace matrix::desktop
