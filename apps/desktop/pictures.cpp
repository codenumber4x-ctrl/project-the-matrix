// The Render page of the window: the picture in the middle, and what only the window does with it.
#include <QFile>
#include <QFileInfo>

#include "apps/desktop/text.hpp"
#include "apps/desktop/view/picture_view.hpp"
#include "apps/desktop/window.hpp"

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
        return job->state == Job::State::kRunning && job->command.name == "RenderImage";
    });
    pictures_->watch(page == "render" && rendering, link_.session().folder());
    if (page != "render") return false;
    const auto item = chosen_of(link_.session(), selection_.ids(), "picture");
    const bool other = (item ? qs(item->id) : QString()) != pictures_->item();
    if (!rendering && (other || pictures_->file().endsWith("preview.png"))) {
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
}

}  // namespace matrix::desktop
