// Menus, keys, and what each entry of the window does.
#include <QApplication>
#include <QDesktopServices>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QMenuBar>
#include <QTabWidget>
#include <QUrl>

#include "apps/desktop/layout.hpp"
#include "apps/desktop/menus.hpp"
#include "apps/desktop/pages/details.hpp"
#include "apps/desktop/pages/outline.hpp"
#include "apps/desktop/panels/plot.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/region_pick.hpp"
#include "apps/desktop/view/results_view.hpp"
#include "apps/desktop/view/view_bar.hpp"
#include "apps/desktop/window.hpp"
#include "apps/desktop/windows/command_window.hpp"
#include "apps/desktop/windows/info.hpp"
#include "apps/desktop/windows/search.hpp"
#include "apps/desktop/windows/settings.hpp"

namespace matrix::desktop {

namespace {

const std::map<QString, Direction> kDirections = {
    {"front", Direction::kFront},  {"back", Direction::kBack}, {"left", Direction::kLeft},
    {"right", Direction::kRight},  {"top", Direction::kTop},   {"bottom", Direction::kBottom},
    {"corner", Direction::kCorner}};

const std::map<QString, ViewStyle> kStyles = {{"solid", ViewStyle::kSolid},
                                              {"see_through", ViewStyle::kSeeThrough},
                                              {"wireframe", ViewStyle::kWireframe},
                                              {"with_mesh", ViewStyle::kWithMesh}};

/// Actions that make no sense without an open project.
bool needs_project(const QString& name) {
    if (!name.startsWith('@')) {
        const auto* info = find_command(name.toStdString());
        return info && info->needs_project;
    }
    static const QStringList kAlways{"@open",
                                     "@recent",
                                     "@settings",
                                     "@quit",
                                     "@theme",
                                     "@larger",
                                     "@smaller",
                                     "@full_screen",
                                     "@tools",
                                     "@all_commands",
                                     "@search",
                                     "@guide",
                                     "@reference",
                                     "@keys",
                                     "@licences",
                                     "@about",
                                     "@group:One file, no project",
                                     "@units"};
    return !kAlways.contains(name);
}

}  // namespace

std::vector<Item> MainWindow::selected_items() const {
    std::vector<Item> found;
    for (const auto& id : selection_.ids()) {
        if (auto item = link_.session().find(id.toStdString())) found.push_back(item.value());
    }
    return found;
}

void MainWindow::run_action(const Action& action) {
    if (!action.command.startsWith('@')) {
        open_command(action);
        return;
    }
    const auto exact = own_.find(action.command);
    if (exact != own_.end()) {
        exact->second();
        return;
    }
    const QString kind = action.command.section(':', 0, 0);
    const QString value = action.command.section(':', 1);
    if (kind == "@page") open_page(value);
    if (kind == "@panel") {
        lower_dock_->show();
        for (int i = 0; i < lower_->count(); ++i) {
            if (lower_->widget(i)->property("panel").toString() == value) lower_->setCurrentIndex(i);
        }
        lower_->currentWidget()->setFocus();
    }
    if (kind == "@look" && kDirections.contains(value)) {
        page() == "results" && results_ ? results_->look_from(kDirections.at(value))
                                        : scene_->look_from(kDirections.at(value));
    }
    if (kind == "@style" && kStyles.contains(value)) {
        page() == "results" && results_ ? results_->set_style(kStyles.at(value))
                                        : scene_->set_style(kStyles.at(value), selection_.ids());
    }
    if (kind == "@area") scene_->set_box_pick(value == "box");
    if (kind == "@pick") region_pick_->set_level(value);
}

void MainWindow::open_command(const Action& action) {
    const auto* info = find_command(action.command.toStdString());
    if (!info || (info->needs_project && !link_.session().is_open())) return;
    if (info->inputs.empty()) {
        link_.run({info->name, Json::object()});
        return;
    }
    Json preset = action.preset;
    if (info->name == "NameRegion") preset.update(region_pick_->chosen());
    for (const auto& input : info->inputs) {  // a region of the outline fills the form
        const auto items = selected_items();
        const auto region = std::ranges::find(items, "region", &Item::kind);
        if (input.name == "region" && input.kind == "any" && region != items.end())
            preset["region"] = region->name;
    }
    (new CommandWindow(*info, link_, selection_, preset, this))->show();
}

void MainWindow::for_selected(const std::string& command, const std::function<Json(const Item&)>& inputs) {
    if (!find_command(command)) return;
    for (const auto& item : selected_items()) link_.run({command, inputs(item)});
}

void MainWindow::open_file_question(const QString& title, bool folder, bool writes,
                                    const std::function<void(const QString&)>& then) {
    auto* dialog = new QFileDialog(this, title);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setFileMode(folder   ? QFileDialog::Directory
                        : writes ? QFileDialog::AnyFile
                                 : QFileDialog::ExistingFile);
    if (writes) dialog->setAcceptMode(QFileDialog::AcceptSave);
    connect(dialog, &QFileDialog::fileSelected, this, then);
    dialog->open();
}

void MainWindow::ask_name() {
    const auto items = selected_items();
    if (items.empty()) return;
    auto* question = new QInputDialog(this);
    question->setAttribute(Qt::WA_DeleteOnClose);
    question->setWindowTitle(tr("Rename"));
    question->setLabelText(tr("New name of %1").arg(qs(items.front().name)));
    question->setTextValue(qs(items.front().name));
    connect(question, &QInputDialog::textValueSelected, this,
            [this, id = items.front().id](const QString& name) {
                if (!name.trimmed().isEmpty())
                    link_.run({"RenameItem", {{"item", id}, {"name", name.trimmed().toStdString()}}});
            });
    question->open();
}

void MainWindow::show_raw(const QString& id) {
    const auto item = link_.session().find(id.toStdString());
    if (!item || item.value().file.empty()) return;
    std::filesystem::path path = link_.session().folder() / item.value().file;
    if (std::filesystem::is_directory(path)) {
        QDesktopServices::openUrl(QUrl::fromLocalFile(qs(path)));
        return;
    }
    QFile file(qs(path));
    constexpr qint64 kMost = 2'000'000;
    if (!file.open(QIODevice::ReadOnly)) {
        say(tr("%1 cannot be read").arg(qs(path)));
        return;
    }
    const QByteArray bytes = file.read(kMost);
    const bool text = !bytes.left(4000).contains('\0');
    show_text(this, qs(item.value().file),
              text ? QString::fromUtf8(bytes)
                   : tr("This file holds numbers, not text: %1, %2 bytes").arg(qs(path)).arg(file.size()),
              true);
}

void MainWindow::open_search() {
    auto* window = new SearchWindow(link_, searchable_, this);
    connect(window, &SearchWindow::wanted, this, &MainWindow::run_action);
    connect(window, &SearchWindow::item_wanted, this, [this](const QString& id) {
        selection_.set({id});
        run_action({{}, "@fit"});
    });
    window->resize(std::min(scaled(620), width() - 40), std::min(scaled(420), height() - 80));
    window->move(mapToGlobal(QPoint((width() - window->width()) / 2, scaled(70))));
    window->show();
}

void MainWindow::make_actions() {
    own_["@open"] = [this] {
        open_file_question(tr("Open project"), true, false,
                           [this](const QString& folder) { open_project_window(folder); });
    };
    own_["@close"] = [this] { link_.close(); };
    own_["@project_folder"] = [this] {
        QDesktopServices::openUrl(QUrl::fromLocalFile(qs(link_.session().folder())));
    };
    own_["@quit"] = [this] { close(); };
    own_["@undo"] = [this] { link_.undo(); };
    own_["@redo"] = [this] { link_.redo(); };
    own_["@copy"] = [this] { copied_ = selection_.ids(); };
    own_["@paste"] = [this] {
        for (const auto& id : copied_) link_.run({"DuplicateItem", {{"item", id.toStdString()}}});
    };
    own_["@rename"] = [this] { ask_name(); };
    own_["@delete"] = [this] {
        for_selected("DeleteItem", [](const Item& item) { return Json{{"item", item.id}}; });
    };
    own_["@suppress"] = [this] {
        for_selected("SuppressItem",
                     [](const Item& item) { return Json{{"item", item.id}, {"on", !item.suppressed}}; });
    };
    own_["@select_all"] = [this] { selection_.set(outline_->shown_ids()); };
    own_["@select_invert"] = [this] {
        QStringList rest = outline_->shown_ids();
        for (const auto& id : selection_.ids()) rest.removeAll(id);
        selection_.set(rest);
    };
    own_["@find"] = [this] {
        left_dock_->show();
        outline_->search()->setFocus();
        outline_->search()->selectAll();
    };
    own_["@search"] = [this] { open_search(); };

    own_["@fit_all"] = [this] { page() == "results" && results_ ? results_->fit() : scene_->fit(); };
    own_["@fit"] = [this] {
        if (page() == "results" && results_) {
            results_->fit();
        } else {
            scene_->fit(selection_.ids());
        }
    };
    own_["@previous_view"] = [this] { scene_->previous_view(); };
    own_["@show_all"] = [this] { scene_->show_all(), outline_->update_hidden(); };
    own_["@hide"] = [this] { scene_->set_visibility(selection_.ids(), false), outline_->update_hidden(); };
    own_["@show"] = [this] { scene_->set_visibility(selection_.ids(), true), outline_->update_hidden(); };
    own_["@hide_others"] = [this] {
        if (!selection_.ids().isEmpty()) scene_->hide_others(selection_.ids()), outline_->update_hidden();
    };
    own_["@section"] = [this] {
        scene_->set_section(!scene_->has_section());
        view_bar_->section()->setChecked(scene_->has_section());
    };
    own_["@measure"] = [this] { scene_->set_measure(view_bar_->measure()->isChecked()); };

    own_["@theme"] = [this] { apply_theme(!is_light(), text_scale()); };
    own_["@larger"] = [this] { apply_theme(is_light(), text_scale() + 0.25); };
    own_["@smaller"] = [this] { apply_theme(is_light(), text_scale() - 0.25); };
    own_["@full_screen"] = [this] { isFullScreen() ? showNormal() : showFullScreen(); };
    own_["@first_layout"] = [this] {
        window_settings().remove("panels");
        for (auto* dock : {left_dock_, lower_dock_}) dock->setFloating(false), dock->show();
        addDockWidget(Qt::LeftDockWidgetArea, left_dock_);
        addDockWidget(Qt::BottomDockWidgetArea, lower_dock_);
        place_panels();
    };
    own_["@settings"] = [this] {
        auto* window = new SettingsWindow(this);
        connect(window, &SettingsWindow::theme_wanted, this, &MainWindow::apply_theme);
        connect(window, &SettingsWindow::unit_wanted, this, &MainWindow::use_unit);
        connect(window, &SettingsWindow::layout_wanted, this, own_["@first_layout"]);
        window->show();
    };

    own_["@open_result"] = [this] {
        open_file_question(tr("Open a result"), false, false,
                           [this](const QString& file) { open_result(file); });
    };
    own_["@filters"] = [this] {
        open_page("results");
        start_results();
        auto* menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        ResultsView::fill_filters(*menu, this);
        menu->popup(QCursor::pos());
    };
    own_["@picture"] = [this] {
        open_file_question(tr("Save picture"), false, true, [this](const QString& file) {
            const QString name = QFileInfo(file).suffix().isEmpty() ? file + ".png" : file;
            const bool good =
                page() == "results" && results_ ? results_->save_picture(name) : scene_->save_picture(name);
            say(good ? tr("Saved %1").arg(name)
                     : tr("%1 cannot be written. Choose another folder").arg(name));
        });
    };
    own_["@export_curves"] = [this] {
        open_file_question(tr("Export table"), false, true, [this](const QString& file) {
            const bool good = plot_->export_table(file);
            say(good ? tr("Saved %1").arg(file)
                     : tr("%1 cannot be written. Choose another folder").arg(file));
        });
    };
    own_["@export_table"] = [this] {
        open_file_question(tr("Export table"), false, true, [this](const QString& file) {
            const auto problem = results_ ? results_->export_table(file) : std::nullopt;
            say(problem ? qs(problem->text) + ". " + qs(problem->fix) : tr("Saved %1").arg(file));
        });
    };
    own_["@raw"] = [this] {
        if (!selection_.ids().isEmpty()) show_raw(selection_.ids().first());
    };
    own_["@tools"] = [this] {
        if (find_command("CheckComputer")) {
            link_.run({"CheckComputer", Json::object()});
        } else {
            say(tr("The tool manager comes in a later version"));
        }
    };

    make_picture_actions();
    own_["@reference"] = [this] { show_reference(this); };
    own_["@keys"] = [this] {
        QList<QStringList> rows;
        for (const auto& [entry, action] : entries_) {
            QStringList keys;
            for (const auto& key : entry->shortcuts()) keys << key.toString(QKeySequence::NativeText);
            if (!keys.isEmpty()) rows.append({QString(entry->text()).remove('&'), keys.join(", ")});
        }
        rows.append({tr("Select several items"), tr("Ctrl or Shift and click")});
        rows.append({tr("Turn, move, and zoom the view"), tr("Left button, middle button, and wheel")});
        show_table(this, tr("Quick keys"), {}, {tr("Action"), tr("Keys")}, rows);
    };
    own_["@guide"] = [this] {
        show_text(this, tr("First steps"),
                  tr("<ol><li><b>Build:</b> import a shape. STL and OBJ files hold no unit, so say in which "
                     "unit it is.</li>"
                     "<li><b>Mesh:</b> select the part and choose Generate mesh.</li>"
                     "<li><b>Physics:</b> choose a material, then add holds and loads.</li>"
                     "<li><b>Study:</b> choose Check, correct what it finds, and choose Run.</li>"
                     "<li><b>Results:</b> choose the value that the colour shows, and add filters.</li></ol>"
                     "<p>Pages can be used in any order. Everything can be undone with Ctrl+Z. "
                     "Press Ctrl+K to find any action by name.</p>"));
    };
    own_["@about"] = [this] {
        show_text(this, tr("About"),
                  tr("<h3>The Matrix 0.0.1</h3><p>Simulates robots and their surroundings. The first body "
                     "has human-like "
                     "muscles.</p><p>Made with Qt %1 and ParaView 6.2.1.</p><p>It never connects to the "
                     "internet by "
                     "itself.</p>")
                      .arg(qVersion()));
    };
    own_["@licences"] = [this] {
        show_text(this, tr("Licences"),
                  tr("<p>This window uses Qt (LGPL 3), ParaView and VTK (BSD 3-Clause), and nlohmann JSON "
                     "(MIT).</p>"
                     "<p>Each solver and mesher has its own licence, and runs as its own program. The full "
                     "list is in "
                     "docs/build/build-and-release.md.</p>"
                     "<p>Shapes of BodyParts3D are CC BY 4.0, and those of Z-Anatomy are CC BY-SA 4.0. Name "
                     "them when you "
                     "share a picture.</p>"));
    };
}

void MainWindow::fill_all_commands(QMenu& menu) {
    std::map<std::string, QMenu*> groups;
    for (const auto& info : list_commands()) {
        auto*& group = groups[info.group];
        if (!group) group = menu.addMenu(qs(info.group));
        group->setToolTipsVisible(true);
        const Action action{qs(info.label), qs(info.name), qs(info.help)};
        auto* entry = group->addAction(action.label + (info.inputs.empty() ? "" : "..."), this,
                                       [this, action] { run_action(action); });
        entry->setToolTip(action.tip);
        entries_.emplace_back(entry, action);
    }
}

void MainWindow::make_menus() {
    for (const auto& menu : all_menus()) {
        auto* shown = menuBar()->addMenu(menu.name);
        shown->setToolTipsVisible(true);
        for (const auto& [action, keys] : menu.entries) {
            const QString& name = action.command;
            if (action.label.isEmpty()) {
                shown->addSeparator();
                continue;
            }
            if (name == "@recent" || name == "@panels" || name == "@directions" || name == "@units" ||
                name == "@all_commands" || name.startsWith("@group:")) {
                auto* inner = shown->addMenu(action.label);
                if (name == "@recent") {
                    recent_menu_ = inner;
                    connect(inner, &QMenu::aboutToShow, this, [this, inner] {
                        inner->clear();
                        for (const auto& folder : recent_projects()) {
                            inner->addAction(folder, this, [this, folder] { open_project_window(folder); });
                        }
                        if (inner->isEmpty()) inner->addAction(tr("None yet"))->setEnabled(false);
                    });
                } else if (name == "@panels") {
                    inner->addAction(left_dock_->toggleViewAction());
                    inner->addAction(lower_dock_->toggleViewAction());
                } else if (name == "@directions") {
                    int key = 1;
                    for (const char* side : {"front", "back", "left", "right", "top", "bottom", "corner"}) {
                        inner->addAction(plain(side), QKeySequence(QString("Ctrl+Alt+%1").arg(key++)), this,
                                         [this, side] { run_action({{}, QString("@look:") + side}); });
                    }
                } else if (name == "@units") {
                    for (int i = 0; i < static_cast<int>(std::size(kLengthUnits)); ++i) {
                        inner->addAction(kLengthUnits[i].name, this, [this, i] { use_unit(i); });
                    }
                } else if (name == "@all_commands") {
                    fill_all_commands(*inner);
                } else {
                    const std::string group = name.section(':', 1).toStdString();
                    for (const auto& info : list_commands()) {
                        if (info.group != group) continue;
                        const Action one{qs(info.label), qs(info.name), qs(info.help)};
                        inner->addAction(one.label + "...", this, [this, one] { run_action(one); })
                            ->setToolTip(one.tip);
                    }
                    inner->setEnabled(!inner->isEmpty());
                    if (inner->isEmpty()) inner->menuAction()->setText(action.label + tr("    later"));
                }
                continue;
            }
            auto* entry = shown->addAction(action.label);
            const bool usable = can_run(action) && name != "@later";
            if (!usable) entry->setText(action.label + tr("    later"));
            const auto* info = find_command(name.toStdString());
            entry->setToolTip(!usable                 ? tr("This comes in a later version.")
                              : !action.tip.isEmpty() ? action.tip
                              : info                  ? qs(info->help)
                                                      : QString(action.label).remove('&'));
            QList<QKeySequence> shortcuts;
            for (const auto& key : keys.split(';', Qt::SkipEmptyParts)) shortcuts << QKeySequence(key);
            entry->setShortcuts(shortcuts);
            connect(entry, &QAction::triggered, this, [this, action] { run_action(action); });
            entries_.emplace_back(entry, usable ? action : Action{action.label, "@later"});
            if (usable) searchable_.push_back(action);
        }
    }
    for (const auto& page : all_pages()) {
        const auto number = static_cast<int>(&page - all_pages().data());
        auto* entry = new QAction(tr("Go to the page %1").arg(page.name), this);
        entry->setShortcut(QKeySequence(QString("Ctrl+%1").arg(number + 1)));
        const Action action{entry->text(), "@page:" + page.key};
        connect(entry, &QAction::triggered, this, [this, action] { run_action(action); });
        addAction(entry);
        entries_.emplace_back(entry, action);
        searchable_.push_back(action);
    }
    refresh_actions();
}

void MainWindow::refresh_actions() {
    const Session& session = link_.session();
    const bool open = session.is_open();
    const bool chosen = !selection_.ids().isEmpty();
    static const QStringList kForSelected{"@copy", "@rename", "@delete",      "@suppress",
                                          "@fit",  "@hide",   "@hide_others", "@raw"};
    for (const auto& [entry, action] : entries_) {
        bool usable =
            action.command != "@later" && can_run(action) && (open || !needs_project(action.command));
        if (kForSelected.contains(action.command)) usable = usable && chosen;
        if (action.command == "@undo") usable = usable && session.can_undo();
        if (action.command == "@redo") usable = usable && session.can_redo();
        if (action.command == "@paste")
            usable = usable && !copied_.isEmpty() && find_command("DuplicateItem");
        entry->setEnabled(usable);
    }
}

void MainWindow::show_item_menu(const QPoint& place) {
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const bool chosen = !selection_.ids().isEmpty();
    const auto add = [&](const QString& text, const Action& action) {
        auto* entry = menu->addAction(text, this, [this, action] { run_action(action); });
        entry->setEnabled(can_run(action));
        return entry;
    };
    if (chosen) {
        // Actions that ask for an item of this kind, so that new commands appear here by themselves.
        const auto items = selected_items();
        const std::string kind = items.empty() ? "" : items.front().kind;
        for (const auto& page : all_pages()) {
            for (const auto& action : page.actions) {
                const auto* info = find_command(action.command.toStdString());
                if (!info || !action.preset.empty()) continue;
                const bool fits =
                    std::any_of(info->inputs.begin(), info->inputs.end(), [&](const InputInfo& input) {
                        return (input.kind == "item" || input.kind == "items") && kind_wanted(input) == kind;
                    });
                if (fits) add(action.label + "...", action);
            }
        }
        if (!menu->isEmpty()) menu->addSeparator();
        add(tr("Rename..."), {{}, "@rename"});
        add(tr("Duplicate..."), {{}, "DuplicateItem"});
        add(tr("Suppress, or take back"), {{}, "@suppress"});
        add(tr("Tags..."), {{}, "TagItem"});
        add(tr("Export..."), {{}, "ExportItem"});
        add(tr("Delete"), {{}, "@delete"});
        menu->addSeparator();
        add(tr("Show"), {{}, "@show"});
        add(tr("Hide"), {{}, "@hide"});
        add(tr("Hide others"), {{}, "@hide_others"});
        add(tr("See-through"), {{}, "@style:see_through"});
        add(tr("Zoom to it"), {{}, "@fit"});
        menu->addSeparator();
    }
    add(tr("Show all"), {{}, "@show_all"});
    add(tr("Fit all"), {{}, "@fit_all"});
    if (!chosen) add(tr("Import..."), {{}, "ImportFile"});
    menu->popup(place);
}

}  // namespace matrix::desktop
