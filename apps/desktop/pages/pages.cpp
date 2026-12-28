#include "apps/desktop/pages/pages.hpp"

#include <algorithm>

#include "apps/desktop/text.hpp"

namespace matrix::desktop {

const std::vector<Page>& all_pages() {
    static const std::vector<Page> pages = {build_page(), mesh_page(),    physics_page(), devices_page(),
                                            study_page(), results_page(), world_page(),   render_page()};
    return pages;
}

int page_number(const QString& key) {
    const auto& pages = all_pages();
    const auto found = std::find_if(pages.begin(), pages.end(), [&](const Page& page) {
        return page.key.compare(key, Qt::CaseInsensitive) == 0;
    });
    return found == pages.end() ? -1 : static_cast<int>(found - pages.begin());
}

bool can_run(const Action& action) {
    return action.command.startsWith('@') || find_command(action.command.toStdString()) != nullptr;
}

PageState show_state(const Page& page, const SessionLink& link) {
    const auto belongs = [&](const Command& command) {
        const CommandInfo* info = find_command(command.name);
        return info && info->group == page.group;
    };
    const auto& jobs = link.jobs();
    if (std::any_of(jobs.begin(), jobs.end(),
                    [&](const auto& job) { return job->state == Job::State::kRunning && belongs(job->command); })) {
        return PageState::kBusy;
    }
    if (const Job* failure = link.last_failure(); failure && belongs(failure->command)) {
        return failure->problem.code == "E-MISSING" ? PageState::kMissingTool : PageState::kError;
    }
    const auto items = link.session().items();
    const bool found = std::any_of(items.begin(), items.end(), [&](const Item& item) {
        return std::find(page.kinds.begin(), page.kinds.end(), item.kind) != page.kinds.end();
    });
    return found ? PageState::kNormal : PageState::kEmpty;
}

}  // namespace matrix::desktop
