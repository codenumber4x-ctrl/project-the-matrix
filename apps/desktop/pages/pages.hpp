#pragma once

#include <QString>
#include <vector>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// A button or menu entry. `command` is a name of docs/modules/commands.md, or @name for what only the window
/// does. An entry whose command does not exist yet is shown, but cannot be used.
struct Action {
    QString label{};
    QString command{};
    QString tip{};
    bool main = false;
    Json preset = Json::object();  ///< inputs that are filled in already
};

enum class PageState { kNormal, kEmpty, kBusy, kError, kMissingTool };

/// What a page shows and does. The window draws it, so a page is only a list.
struct Page {
    QString key;
    QString name;
    std::vector<Action> actions;
    std::string group;               ///< every other command of this group is under More
    std::vector<std::string> kinds;  ///< items this page is about. Without any of them it is empty
    QString empty_title;
    QString empty_text;
    std::vector<Action> empty_actions;
    bool later = false;
};

Page build_page();
Page mesh_page();
Page physics_page();
Page devices_page();
Page study_page();
Page results_page();
Page world_page();
Page render_page();

const std::vector<Page>& all_pages();
[[nodiscard]] int page_number(const QString& key);  ///< -1 when there is no such page

/// What the page has to say first. A failure stays until another action works.
PageState show_state(const Page& page, const SessionLink& link);

[[nodiscard]] bool can_run(const Action& action);

}  // namespace matrix::desktop
