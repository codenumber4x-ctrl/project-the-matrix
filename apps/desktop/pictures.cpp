// The Render page of the window: the picture in the middle, and what only the window does with it.
#include <QFile>
#include <QFileInfo>

#include "apps/desktop/panels/timeline.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/picture_view.hpp"
#include "apps/desktop/window.hpp"
#include "apps/desktop/windows/tool_parts.hpp"
#include "core/files/yaml.hpp"

namespace matrix::desktop {
namespace {

/// The chosen item of this kind, or the one that a chosen item belongs to, else the newest.
std::optional<Item> chosen_of(const Session& session, const QStringList& ids, const std::string& kind) {
    std::optional<Item> found;
    bool sure = false;
    for (const auto& item : session.items()) {
        if (item.kind != kind) continue;
        const bool chosen = ids.contains(qs(item.id)) || ids.contains(qs(item.parent));
        if (chosen || !sure) found = item;
        sure = sure || chosen;
    }
    return found;
}

}  // namespace

bool MainWindow::show_pictures(const QString& page) {
    const bool rendering = std::ranges::any_of(link_.jobs(), [](const auto& job) {
        const auto& name = job->command.name;
        return job->state == Job::State::kRunning && (name == "RenderImage" || name == "RenderAnimation");
    });
    pictures_->watch(page == "render" && rendering);
    if (page != "render") return false;
    const auto item = chosen_of(link_.session(), selection_.ids(), "picture");
    if (!rendering && (item ? qs(item->id) : QString()) != pictures_->item()) {
        pictures_->show_item(item, link_.session().folder());
        timeline_->set_times(pictures_->times());
    } else if (!rendering && item && pictures_->file().endsWith("preview.png")) {
        pictures_->show_item(item, link_.session().folder());
    }
    return item.has_value() || rendering;
}

void MainWindow::make_picture_actions() {
    own_["@save_shown_picture"] = [this] {
        if (pictures_->file().isEmpty()) return say(tr("There is no picture yet. Render one first"));
        open_file_question(tr("Save picture"), false, true, [this](const QString& file) {
            const QString name = QFileInfo(file).suffix().isEmpty() ? file + ".png" : file;
            QFile::remove(name);  // the question asked before
            say(QPixmap(pictures_->file()).save(name)
                    ? tr("Saved %1").arg(name)
                    : tr("%1 cannot be written. Choose another folder").arg(name));
        });
    };
    own_["@tool_parts"] = [this] {
        const auto& session = link_.session();
        const auto camera = chosen_of(session, selection_.ids(), "camera");
        if (!camera) return say(tr("Add a camera first"));
        const auto text = session.text(camera->file);
        const auto content = text ? yaml::read(text.value(), camera->file) : Outcome<Json>(text.problem());
        if (!content) return say(qs(content.problem().text));
        std::string tool = content.value().value("renderer", "");
        if (const auto known = link_.session().execute({"ListLooks", Json::object()});
            known && tool.empty()) {
            tool = known.value().value["renderers"][0]["name"];
        }
        std::vector<ToolParts::Place> places;
        const auto own = "own." + tool;
        places.push_back(
            {tr("Method of %1").arg(qs(camera->name)), camera->id, own + ".integrator", "integrator"});
        places.push_back({tr("Rays of %1").arg(qs(camera->name)), camera->id, own + ".sampler", "sampler"});
        places.push_back({tr("Film of %1").arg(qs(camera->name)), camera->id, own + ".film", "film"});
        places.push_back({tr("Lens of %1").arg(qs(camera->name)), camera->id, "camera." + own, "camera"});
        const auto lights = content.value().value("lights", Json::array());
        for (std::size_t i = 0; i < lights.size(); ++i) {
            places.push_back({tr("Light %1 of %2").arg(i + 1).arg(qs(camera->name)), camera->id,
                              std::format("lights[{}].{}", i, own), "light"});
        }
        for (const auto& item : session.items()) {
            if (item.kind == "material")
                places.push_back(
                    {tr("Look of %1").arg(qs(item.name)), item.id, "optical." + own, "material"});
        }
        auto* window = new ToolParts(link_, tool, std::move(places), this);
        window->setAttribute(Qt::WA_DeleteOnClose);
        window->show();
    };
}

}  // namespace matrix::desktop
