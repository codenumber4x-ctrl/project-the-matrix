#pragma once

#include <QMainWindow>
#include <QWidget>

#include "apps/desktop/panels/python_watch.hpp"
#include "apps/desktop/session.hpp"

class QPushButton;
class pqPythonShell;

namespace matrix::desktop {

/// Python inside the program, on the open project. Each action of the window shows its line here.
class ConsolePanel : public QWidget {
    Q_OBJECT
  public:
    ConsolePanel(SessionLink& link, QMainWindow* window, QWidget* parent = nullptr);

    /// Runs lines as if they were typed. Starts Python when it is not running yet. While a script runs, they
    /// wait for its end.
    void run(const QString& lines);
    /// Ends the script that runs now.
    void stop();
    [[nodiscard]] bool is_busy() const { return busy_; }
    [[nodiscard]] QString text() const;

  protected:
    void showEvent(QShowEvent* event) override;

  private:
    void start();
    void meet_project();
    void set_busy(bool busy);
    void run_waiting();
    void give_turn();

    SessionLink& link_;
    QMainWindow* window_;
    pqPythonShell* shell_ = nullptr;
    QPushButton* stop_ = nullptr;
    QStringList waiting_;  ///< lines from before Python was started, or while it was busy
    bool busy_ = false;
    bool had_focus_ = false;
    PythonWatch watch_;
};

}  // namespace matrix::desktop
