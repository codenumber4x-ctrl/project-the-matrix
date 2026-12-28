#include "apps/desktop/window.hpp"

#include <QCloseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QFileInfo>
#include <QHeaderView>
#include <QLabel>
#include <QMimeData>
#include <QPushButton>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>
#include <algorithm>
#include <array>

#include "apps/desktop/icons.hpp"
#include "apps/desktop/layout.hpp"
#include "apps/desktop/pages/details.hpp"
#include "apps/desktop/pages/outline.hpp"
#include "apps/desktop/pages/results_panel.hpp"
#include "apps/desktop/panels/console.hpp"
#include "apps/desktop/panels/history.hpp"
#include "apps/desktop/panels/jobs.hpp"
#include "apps/desktop/panels/log.hpp"
#include "apps/desktop/panels/plot.hpp"
#include "apps/desktop/panels/problems.hpp"
#include "apps/desktop/panels/timeline.hpp"
#include "apps/desktop/text.hpp"
#include "apps/desktop/view/picture_view.hpp"
#include "apps/desktop/view/region_pick.hpp"
#include "apps/desktop/view/results_view.hpp"
#include "apps/desktop/view/view_bar.hpp"
#include "apps/desktop/windows/info.hpp"
#include "apps/desktop/windows/settings.hpp"
#include "apps/desktop/windows/start.hpp"

namespace matrix::desktop {

namespace {

constexpr int kLayoutVersion = 1;

/// The file with the values of a run: one that is named, or the best one in its folder.
QString result_file(const Item& run, const std::filesystem::path& project) {
    if (run.settings.contains("result") && run.settings["result"].is_string()) {
        return qs(project / run.settings["result"].get<std::string>());
    }
    std::filesystem::path place = project / run.file;
    std::error_code error;
    if (run.file.empty()) place = project / "runs" / run.id;
    if (!std::filesystem::is_directory(place, error)) {
        const auto end = place.extension();
        if (end == ".vtu" || end == ".pvd" || end == ".vtkhdf") return qs(place);
        place = place.parent_path();
    }
    QString found;
    for (const char* end : {".vtu", ".vtkhdf", ".pvd"}) {
        for (const auto& entry : std::filesystem::directory_iterator(place, error)) {
            if (entry.path().extension() == end) found = qs(entry.path());
        }
    }
    return found;
}

}  // namespace

MainWindow::MainWindow(Session& session, QWidget* parent)
    : QMainWindow(parent), link_(session), whole_(new QStackedWidget), start_(new StartScreen) {
    setWindowTitle(tr("The Matrix"));
    setAcceptDrops(true);
    setMinimumSize(900, 560);
    auto* work = new QWidget;
    auto* column = new QVBoxLayout(work);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(make_top_bar());
    column->addWidget(make_page_area(), 1);
    whole_->addWidget(start_);
    whole_->addWidget(work);
    setCentralWidget(whole_);
    make_docks();
    status_ = new QLabel(tr("Ready"));
    statusBar()->addWidget(status_, 1);
    make_actions();
    make_menus();
    connect_parts();
    for (auto* header : findChildren<QHeaderView*>()) header->setAccessibleName(tr("Names of the columns"));
    use_unit(window_settings().value("length_unit", 0).toInt());
    if (!restoreGeometry(window_settings().value("place").toByteArray())) resize(1440, 900);
    refresh_project();
    open_page("build");
}

MainWindow::~MainWindow() = default;

QWidget* MainWindow::make_top_bar() {
    auto* bar = new QWidget;
    auto* row = new QHBoxLayout(bar);
    row->setContentsMargins(scaled(12), scaled(8), scaled(8), scaled(6));
    row->setSpacing(scaled(8));
    project_name_ = new QLabel;
    project_name_->setProperty("role", "name");
    project_note_ = new QLabel;
    project_note_->setProperty("role", "hint");
    auto* search = new QPushButton(tr("Search commands and parts   Ctrl+K"));
    search->setObjectName("search");
    search->setStyleSheet("text-align: left;");
    search->setMinimumWidth(scaled(150));
    search->setMaximumWidth(scaled(340));
    search->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    connect(search, &QPushButton::clicked, this, [this] { run_action({{}, "@search"}); });
    units_box_ = new QComboBox;
    units_box_->setAccessibleName(tr("Units shown"));
    units_box_->setToolTip(
        tr("What lengths in the 3D view are shown in. Files and results keep their own unit."));
    for (const auto& unit : kLengthUnits) units_box_->addItem(tr("Lengths: %1").arg(unit.name));
    connect(units_box_, &QComboBox::activated, this, &MainWindow::use_unit);
    auto* place = new QComboBox;
    place->addItem(tr("This computer"));
    place->setAccessibleName(tr("Where studies run"));
    place->setToolTip(tr("Studies run on this computer. Clusters come in a later version."));
    jobs_button_ = new QPushButton(tr("Jobs"));
    connect(jobs_button_, &QPushButton::clicked, this, [this] { run_action({{}, "@panel:jobs"}); });
    row->addWidget(project_name_);
    row->addWidget(project_note_);
    row->addStretch(1);
    row->addWidget(search, 6);
    row->addStretch(1);
    row->addWidget(units_box_);
    row->addWidget(place);
    row->addWidget(jobs_button_);
    return bar;
}

QWidget* MainWindow::make_page_area() {
    auto* area = new QWidget;
    auto* column = new QVBoxLayout(area);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    pages_ = new QTabBar;
    pages_->setObjectName("pages");
    pages_->setAccessibleName(tr("Pages"));
    pages_->setExpanding(false);
    pages_->setDrawBase(false);
    pages_->setUsesScrollButtons(true);
    column->addWidget(pages_);

    sides_ = new QSplitter(Qt::Horizontal);
    sides_->setChildrenCollapsible(false);
    auto* centre = new QWidget;
    auto* rows = new QVBoxLayout(centre);
    rows->setContentsMargins(scaled(8), scaled(8), scaled(4), 0);
    rows->setSpacing(scaled(8));
    view_bar_ = new ViewBar;
    auto* top = new QHBoxLayout;
    top->setSpacing(scaled(8));
    for (const auto& page : all_pages()) {
        const int tab = pages_->addTab(page.name);
        if (page.later) pages_->setTabToolTip(tab, page.empty_text);
        auto* bar = new QWidget;
        auto* flow = new FlowLayout(bar, scaled(6));
        for (const auto& action : page.actions) {
            auto* button = new QPushButton(action.label);
            button->setProperty("main", action.main);
            button->setEnabled(can_run(action));
            button->setToolTip(
                button->isEnabled() ? action.tip : action.tip + "\n" + tr("This comes in a later version."));
            connect(button, &QPushButton::clicked, this, [this, action] { run_action(action); });
            flow->addWidget(button);
        }
        // Commands that this list does not know, such as those of a plugin, have a place too.
        std::vector<Action> more;
        for (const auto& info : list_commands()) {
            const bool known =
                std::any_of(page.actions.begin(), page.actions.end(),
                            [&](const Action& action) { return action.command.toStdString() == info.name; });
            if (info.group == page.group && !known)
                more.push_back({qs(info.label), qs(info.name), qs(info.help)});
        }
        if (!more.empty()) {
            auto* button = new QToolButton;
            button->setText("···");
            button->setObjectName("more");
            button->setAccessibleName(tr("More actions"));
            button->setToolTip(tr("More actions"));
            button->setPopupMode(QToolButton::InstantPopup);
            auto* menu = new QMenu(button);
            menu->setToolTipsVisible(true);
            for (const auto& action : more) {
                auto* entry =
                    menu->addAction(action.label + "...", this, [this, action] { run_action(action); });
                entry->setToolTip(action.tip);
            }
            button->setMenu(menu);
            flow->addWidget(button);
        }
        top->addWidget(bar, 1);
        page_bars_.push_back(bar);
    }
    top->addStretch();
    top->addWidget(view_bar_->corner(), 0, Qt::AlignTop);
    rows->addLayout(top);
    rows->addWidget(view_bar_);
    middle_ = new QStackedWidget;
    scene_ = new SceneView;
    results_place_ = new QWidget;
    new QVBoxLayout(results_place_);
    results_place_->layout()->setContentsMargins(0, 0, 0, 0);
    middle_->addWidget(scene_);
    middle_->addWidget(results_place_);
    pictures_ = new PictureView;
    middle_->addWidget(pictures_);
    rows->addWidget(middle_, 1);
    timeline_ = new Timeline;
    rows->addWidget(timeline_);
    right_ = new QStackedWidget;
    details_ = new Details(link_, selection_);
    right_->addWidget(details_);
    right_->setMinimumWidth(scaled(230));
    sides_->addWidget(centre);
    sides_->addWidget(right_);
    sides_->setStretchFactor(0, 1);
    sides_->setStretchFactor(1, 0);
    column->addWidget(sides_, 1);
    return area;
}

void MainWindow::make_docks() {
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    outline_ = new Outline(link_, selection_);
    left_dock_ = new QDockWidget(tr("Outline"));
    left_dock_->setObjectName("outline_dock");
    left_dock_->setWidget(outline_);
    addDockWidget(Qt::LeftDockWidgetArea, left_dock_);

    lower_ = new QTabWidget;
    lower_->setObjectName("lower");
    lower_->setDocumentMode(true);
    lower_->tabBar()->setDrawBase(false);
    problems_ = new ProblemsPanel(link_, selection_);
    history_ = new HistoryPanel(link_);
    console_ = new ConsolePanel(link_, this);
    plot_ = new PlotView;
    plot_place_ = new QStackedWidget;
    auto* none = new QLabel(
        tr("No curves yet. Choose Plot on the Results page, or any action that answers with a series of "
           "values."));
    none->setProperty("role", "hint");
    none->setWordWrap(true);
    none->setAlignment(Qt::AlignTop);
    none->setMargin(scaled(12));
    auto* with_buttons = new QWidget;
    auto* row = new QHBoxLayout(with_buttons);
    row->setContentsMargins(0, 0, scaled(8), scaled(8));
    row->addWidget(plot_, 1);
    auto* save = new QPushButton(tr("Export table"));
    save->setToolTip(tr("Saves the curves as CSV, with their units."));
    connect(save, &QPushButton::clicked, this, [this] { run_action({{}, "@export_curves"}); });
    row->addWidget(save, 0, Qt::AlignTop);
    plot_place_->addWidget(none);
    plot_place_->addWidget(with_buttons);
    const auto add = [this](QWidget* panel, const QString& name, const char* key) {
        panel->setProperty("panel", key);
        lower_->addTab(panel, name);
    };
    add(problems_, tr("Problems"), "problems");
    add(new JobsPanel(link_), tr("Jobs"), "jobs");
    add(plot_place_, tr("Plots"), "plots");
    add(console_, tr("Python"), "python");
    add(new LogPanel(link_), tr("Log"), "log");
    add(history_, tr("History"), "history");
    for (const auto& name : {tr("Timeline"), tr("Sound")}) {
        const int tab = lower_->addTab(new QWidget, name);
        lower_->setTabEnabled(tab, false);
        lower_->setTabToolTip(tab, tr("This comes in a later version."));
    }
    lower_dock_ = new QDockWidget(tr("Problems, jobs, and output"));
    lower_dock_->setObjectName("lower_dock");
    lower_dock_->setWidget(lower_);
    addDockWidget(Qt::BottomDockWidgetArea, lower_dock_);
}

void MainWindow::connect_parts() {
    connect(pages_, &QTabBar::currentChanged, this, [this] { draw_page(); });
    connect(&link_, &SessionLink::opened, this, [this] {
        selection_.set({});
        shown_run_.clear();
        if (results_) results_->close_file();
        if (link_.session().is_open()) remember_opening(qs(link_.session().folder()));
        refresh_project();
        // Hidden panels take no size, so they get their place when a project shows them.
        if (link_.session().is_open()) place_panels();
        open_page("build");
    });
    connect(&link_, &SessionLink::changed, this, [this] {
        refresh_project();
        draw_page();
        refresh_actions();
    });
    connect(&link_, &SessionLink::jobs_changed, this, [this] {
        const int running = link_.running();
        jobs_button_->setText(running > 0 ? tr("Jobs (%1)").arg(running) : tr("Jobs"));
        lower_->setTabText(1, tr("Jobs (%1)").arg(running));
        for (const auto& job : link_.jobs()) {
            if (job->state == Job::State::kRunning)
                say(job->label + ": " + (job->text.isEmpty() ? tr("running") : job->text));
        }
        if (running == 0 && !link_.jobs().empty()) say(tr("Ready"));
        if (page() == "render") middle_->setCurrentIndex(show_pictures("render") ? 2 : 0);
    });
    connect(&link_, &SessionLink::acted, this, [this](const QString&, const QString& label) {
        say(tr("%1: done").arg(label));
        refresh_actions();  // at once, so that a quick Ctrl+Z and Ctrl+Y both count
    });
    connect(&link_, &SessionLink::failed, this, [this](const QString& label, const Problem& problem) {
        say(label + ": " + qs(problem.text));
        lower_->setCurrentIndex(0);
    });
    connect(&link_, &SessionLink::reported, this, [this](const QString& label, const Json& value) {
        if (const auto curves = read_curves(value, label)) {
            plot_answer(*curves);
        } else if (value.is_structured() && !value.empty()) {
            show_answer(this, label, value);
        }
    });
    connect(&selection_, &Selection::changed, this, [this] {
        QStringList drawn = selection_.ids();
        for (const auto& item : link_.session().items()) {
            // A mesh and its part stand for each other, whichever of the two is drawn.
            if (item.kind != "mesh" || item.parent.empty()) continue;
            if (drawn.contains(qs(item.id)))
                drawn << qs(item.parent);
            else if (drawn.contains(qs(item.parent)))
                drawn << qs(item.id);
        }
        scene_->highlight(drawn);
        refresh_actions();
        if (page() == "results") show_run();
        if (page() == "render") draw_page();
    });
    connect(scene_, &SceneView::picked, this, [this](const QStringList& ids, bool add) {
        QStringList now = add ? selection_.ids() : QStringList();
        for (const auto& id : ids) {
            if (add && now.removeAll(id) > 0) continue;
            now << id;
        }
        selection_.set(now);
    });
    connect(scene_, &SceneView::menu_wanted, this, &MainWindow::show_item_menu);
    region_pick_ = new RegionPick(link_.session(), scene_, this);
    connect(region_pick_, &RegionPick::told, scene_->notes(), &ViewNotes::set_text);
    connect(scene_, &SceneView::load_progress, this, [this](int done, int all) {
        say(done < all ? tr("Loading %1 of %2 shapes").arg(done).arg(all) : tr("Ready"));
        scene_->notes()->set_text(done < all ? tr("Loading %1 of %2 shapes").arg(done).arg(all) : QString());
    });
    connect(scene_, &SceneView::cannot_draw, this, [this](const QString& id, const QString& why) {
        const auto item = link_.session().find(id.toStdString());
        problems_->note(
            item ? qs(item.value().name) : id,
            {"E-FORMAT", why.toStdString(), tr("Import it again, or repair its file").toStdString()},
            "failed");
    });
    connect(outline_, &Outline::menu_wanted, this, &MainWindow::show_item_menu);
    connect(outline_, &Outline::opened, this, [this](const QString& id) {
        const auto item = link_.session().find(id.toStdString());
        if (!item) return;
        const auto& pages = all_pages();
        // An item opens on its own page: a mesh on Mesh, and a run on Results.
        for (const auto& one : pages) {
            if (one.key == "physics" ||
                std::find(one.kinds.begin(), one.kinds.end(), item.value().kind) == one.kinds.end()) {
                continue;
            }
            open_page(one.key);
            break;
        }
        run_action({{}, "@fit"});
    });
    outline_->set_hidden_check([this](const QString& id) { return scene_->is_hidden(id); });
    connect(details_, &Details::wanted, this, &MainWindow::run_action);
    connect(details_, &Details::raw_wanted, this, &MainWindow::show_raw);
    connect(view_bar_, &ViewBar::wanted, this, [this](const QString& name) { run_action({{}, name}); });
    connect(start_, &StartScreen::wanted, this, &MainWindow::run_action);
    connect(start_, &StartScreen::project_wanted, this, &MainWindow::open_project_window);
    connect(problems_, &ProblemsPanel::counted, this,
            [this](int count) { lower_->setTabText(0, tr("Problems (%1)").arg(count)); });
    connect(timeline_, &Timeline::moved, this, [this](double time) {
        if (page() == "render") {
            pictures_->set_time(time);
        } else if (results_) {
            results_->set_time(time);
        }
    });
    lower_->setTabText(0, tr("Problems (%1)").arg(problems_->count()));
    lower_->setTabText(1, tr("Jobs (0)"));
}

void MainWindow::say(const QString& text) { status_->setText(text); }

QString MainWindow::page() const { return all_pages()[static_cast<std::size_t>(pages_->currentIndex())].key; }

void MainWindow::open_page(const QString& key) {
    const int number = page_number(key);
    if (number < 0) return;
    if (pages_->currentIndex() == number) {
        draw_page();
    } else {
        pages_->setCurrentIndex(number);
    }
}

void MainWindow::open_project_window(const QString& folder) { link_.open(folder); }

void MainWindow::refresh_project() {
    const Session& session = link_.session();
    const bool open = session.is_open();
    whole_->setCurrentIndex(open ? 1 : 0);
    left_dock_->setVisible(open);
    lower_dock_->setVisible(open);
    if (!open) {
        setWindowTitle(tr("The Matrix"));
        start_->refresh();
        // The start screen names missing tools, as soon as something can look for them.
        if (!asked_tools_ && find_command("CheckComputer")) {
            asked_tools_ = true;
            const auto answer = link_.session().execute({"CheckComputer", Json::object()});
            if (answer && answer.value().value.contains("tools"))
                start_->show_tools(answer.value().value["tools"]);
        }
        return;
    }
    const Json settings = session.settings();
    const QString folder = qs(session.folder());
    const QString name = settings.contains("name") && settings["name"].is_string()
                             ? qs(settings["name"].get<std::string>())
                             : QFileInfo(folder).completeBaseName();
    project_name_->setText(name);
    project_name_->setToolTip(folder);
    const auto items = session.items();
    const auto count = [&](const char* kind) {
        return std::count_if(items.begin(), items.end(), [&](const Item& item) { return item.kind == kind; });
    };
    const auto parts = count("part");
    project_note_->setText(parts == 1 ? tr("1 part") : tr("%1 parts").arg(parts));
    setWindowTitle(name + " - " + tr("The Matrix"));
}

void MainWindow::draw_page() {
    const auto number = static_cast<std::size_t>(pages_->currentIndex());
    const Page& now = all_pages()[number];
    for (std::size_t i = 0; i < page_bars_.size(); ++i)
        page_bars_[i]->setVisible(i == number && !now.actions.empty());
    details_->show_page(now);
    const bool shows_results = now.key == "results";
    if (shows_results && isVisible()) start_results();
    const bool has_result = shows_results && results_ && !results_->file().isEmpty();
    const bool has_picture = show_pictures(now.key);
    middle_->setCurrentIndex(shows_results && results_ ? 1 : has_picture ? 2 : 0);
    if (has_result && page_drawn_ != now.key) timeline_->set_times(results_->times());
    page_drawn_ = now.key;
    timeline_->setVisible(has_result || has_picture);
    right_->setCurrentIndex(has_result ? 1 : 0);
    view_bar_->section()->setVisible(!shows_results && !has_picture);
    view_bar_->measure()->setVisible(!shows_results && !has_picture);
    if (shows_results || has_picture || !link_.session().is_open()) return;

    std::vector<Item> drawn;
    const auto items = link_.session().items();
    std::set<std::string> meshed;
    if (now.key == "mesh") {
        for (const auto& item : items) {
            if (item.kind != "mesh" || item.suppressed) continue;
            meshed.insert(item.parent);
            drawn.push_back(item);
        }
        // A mesh looks like its part, so it takes its colour.
        for (auto& mesh : drawn) {
            for (const auto& item : items) {
                if (item.id != mesh.parent) continue;
                mesh.settings["tissue"] = tissue_of(item);
            }
        }
    }
    for (const auto& item : items) {
        if (item.kind == "part" && !item.suppressed && !meshed.contains(item.id)) drawn.push_back(item);
    }
    scene_->show_meshes(!meshed.empty());
    scene_->draw_scene(drawn, link_.session().folder());
}

void MainWindow::start_results() {
    if (!results_) {
        results_ = new ResultsView(this);
        results_place_->layout()->addWidget(results_);
        results_panel_ = new ResultsPanel(*results_);
        right_->addWidget(results_panel_);
        connect(results_panel_, &ResultsPanel::raw_wanted, this, [this] { show_raw(shown_run_); });
    }
    show_run();
}

void MainWindow::show_run() {
    if (!results_) return;
    std::optional<Item> run;
    for (const auto& item : link_.session().items()) {
        if (item.kind != "run" || item.state == "running") continue;
        const bool chosen = selection_.ids().contains(qs(item.id));
        // The newest run, unless another one is selected.
        if (chosen || !run || !selection_.ids().contains(qs(run->id))) run = item;
    }
    if (!run || qs(run->id) == shown_run_) return;
    shown_run_ = qs(run->id);
    const QString file = result_file(*run, link_.session().folder());
    const auto problem = results_->open_file(file.isEmpty() ? qs(run->file) : file, qs(run->name));
    if (problem) {
        say(qs(problem->text));
        problems_->note(qs(run->name), *problem, "failed");
        lower_->setCurrentIndex(0);
    } else {
        results_panel_->show_run(qs(run->name), look_of(run->state).word);
        timeline_->set_times(results_->times());
    }
    draw_page();
}

void MainWindow::open_result(const QString& file) {
    open_page("results");
    start_results();
    const auto problem = results_->open_file(file, QFileInfo(file).fileName());
    if (problem) {
        problems_->note(QFileInfo(file).fileName(), *problem, "failed");
        say(qs(problem->text));
    } else {
        results_panel_->show_run(QFileInfo(file).completeBaseName(), file);
        timeline_->set_times(results_->times());
    }
    draw_page();
}

void MainWindow::plot_answer(const PlotData& data) {
    plot_->plot(data);
    plot_place_->setCurrentIndex(1);
    lower_->setCurrentWidget(plot_place_);
}

void MainWindow::use_unit(int number) {
    unit_ = std::clamp(number, 0, static_cast<int>(std::size(kLengthUnits)) - 1);
    window_settings().setValue("length_unit", unit_);
    units_box_->setCurrentIndex(unit_);
    const auto& unit = kLengthUnits[static_cast<std::size_t>(unit_)];
    scene_->set_unit(unit.name, unit.metres);
}

void MainWindow::apply_theme(bool light, double scale) {
    set_theme(light, scale);
    keep_theme(light, text_scale());
    right_->setMinimumWidth(scaled(230));
    scene_->restyle();
    if (results_) results_->restyle();
    outline_->refresh_outline();
    history_->refresh();
    problems_->show_problems();
    details_->refresh();
    if (!link_.session().is_open()) start_->refresh();
}

void MainWindow::save_layout() {
    window_settings().setValue("place", saveGeometry());
    if (link_.session().is_open()) window_settings().setValue("panels", saveState(kLayoutVersion));
}

void MainWindow::place_panels() {
    if (restoreState(window_settings().value("panels").toByteArray(), kLayoutVersion)) return;
    resizeDocks({left_dock_}, {scaled(300)}, Qt::Horizontal);
    resizeDocks({lower_dock_}, {scaled(250)}, Qt::Vertical);
    sides_->setSizes({scaled(840), scaled(320)});
}

bool MainWindow::settled() const { return !scene_->loading() && link_.running() == 0; }

bool MainWindow::save_window_picture(const QString& file) {
    scene_->render_now();
    return grab().save(file);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    save_layout();
    event->accept();
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void MainWindow::dropEvent(QDropEvent* event) {
    for (const auto& url : event->mimeData()->urls()) {
        const QString file = url.toLocalFile();
        if (file.isEmpty()) continue;
        if (QFileInfo(file).isDir()) {
            open_project_window(file);
        } else {
            open_command({tr("Import"), "ImportFile", {}, false, {{"path", file.toStdString()}}});
        }
        return;
    }
}

}  // namespace matrix::desktop
