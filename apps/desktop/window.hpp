#pragma once

#include <QActionGroup>
#include <QLabel>
#include <QMainWindow>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>
#include <functional>
#include <map>

#include "apps/desktop/pages/pages.hpp"

class QComboBox;
class QPushButton;
class QSplitter;

namespace matrix::desktop {

class ConsolePanel;
class Details;
class HistoryPanel;
class Outline;
class PictureView;
class PlotView;
class ProblemsPanel;
class RegionPick;
class ResultsPanel;
class ResultsView;
class SceneView;
class StartScreen;
class Timeline;
class ViewBar;
struct PlotData;

/// The whole window. It puts the parts together, and turns buttons, menus, and keys into commands.
class MainWindow : public QMainWindow {
    Q_OBJECT
  public:
    explicit MainWindow(Session& session, QWidget* parent = nullptr);
    ~MainWindow() override;

    void open_page(const QString& key);
    [[nodiscard]] QString page() const;
    void open_project_window(const QString& folder);
    /// Shows a file with results that need not belong to a project.
    void open_result(const QString& file);
    /// Does one entry of a menu, button, or search: a command, or what only the window does.
    void run_action(const Action& action);
    void apply_theme(bool light, double text_scale);
    /// A true picture of the window, once everything asked for is drawn.
    bool save_window_picture(const QString& file);
    /// Nothing is loading any more.
    [[nodiscard]] bool settled() const;

    [[nodiscard]] SessionLink& link() { return link_; }
    [[nodiscard]] const SessionLink& link() const { return link_; }
    [[nodiscard]] Selection& selection() { return selection_; }
    [[nodiscard]] SceneView* scene() const { return scene_; }
    [[nodiscard]] ResultsView* results() const { return results_; }
    [[nodiscard]] Outline* outline() const { return outline_; }
    [[nodiscard]] Details* details() const { return details_; }
    [[nodiscard]] QTabWidget* lower() const { return lower_; }
    [[nodiscard]] ConsolePanel* console() const { return console_; }
    [[nodiscard]] PictureView* pictures() const { return pictures_; }
    [[nodiscard]] Timeline* timeline() const { return timeline_; }
    [[nodiscard]] PlotView* plot() const { return plot_; }

  protected:
    void closeEvent(QCloseEvent* event) override;
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

  private:
    // window.cpp: the parts
    QWidget* make_top_bar();
    QWidget* make_page_area();
    void make_docks();
    void connect_parts();
    void refresh_project();
    void draw_page();
    void show_run();
    void start_results();
    /// Draws the middle of the Render page. False if there is no picture to show.
    bool show_pictures(const QString& page);
    void make_picture_actions();
    void plot_answer(const PlotData& data);
    void say(const QString& text);
    void use_unit(int number);
    void save_layout();
    void place_panels();

    // actions.cpp: menus, keys, and what each entry does
    void make_menus();
    void make_actions();
    void refresh_actions();
    void open_command(const Action& action);
    void for_selected(const std::string& command, const std::function<Json(const Item&)>& inputs);
    void ask_name();
    void open_search();
    void open_file_question(const QString& title, bool folder, bool writes,
                            const std::function<void(const QString&)>& then);
    void show_raw(const QString& id);
    void show_item_menu(const QPoint& place);
    void fill_all_commands(QMenu& menu);
    [[nodiscard]] std::vector<Item> selected_items() const;

    SessionLink link_;
    Selection selection_;
    std::map<QString, std::function<void()>> own_;  ///< actions that only the window has, by name
    std::vector<std::pair<QAction*, Action>> entries_;
    std::vector<Action> searchable_;
    QMenu* recent_menu_ = nullptr;
    QStringList copied_;
    int unit_ = 0;
    bool asked_tools_ = false;

    QStackedWidget* whole_;  ///< the start screen, or the work
    StartScreen* start_;
    QLabel *project_name_, *project_note_;
    QPushButton* jobs_button_;
    QComboBox* units_box_;
    QTabBar* pages_;
    std::vector<QWidget*> page_bars_;
    ViewBar* view_bar_;
    QSplitter* sides_;
    QStackedWidget *middle_, *right_;
    SceneView* scene_;
    RegionPick* region_pick_;
    QWidget* results_place_;
    ResultsView* results_ = nullptr;
    ResultsPanel* results_panel_ = nullptr;
    Timeline* timeline_;
    PictureView* pictures_;
    Details* details_;
    Outline* outline_;
    QDockWidget *left_dock_, *lower_dock_;
    QTabWidget* lower_;
    ProblemsPanel* problems_;
    HistoryPanel* history_;
    ConsolePanel* console_;
    PlotView* plot_;
    QStackedWidget* plot_place_;
    QLabel* status_;
    QString shown_run_, page_drawn_;
};

}  // namespace matrix::desktop
