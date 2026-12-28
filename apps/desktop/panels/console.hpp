#pragma once

#include <QMainWindow>
#include <QWidget>

#include "apps/desktop/session.hpp"

class pqPythonShell;

namespace matrix::desktop {

/// Python inside the program, on the open project. Each action of the window shows its line here.
class ConsolePanel : public QWidget {
    Q_OBJECT
  public:
    ConsolePanel(SessionLink& link, QMainWindow* window, QWidget* parent = nullptr);

    /// Runs lines as if they were typed. Starts Python when it is not running yet.
    void run(const QString& lines);
    void run_script(const QString& file);
    [[nodiscard]] QString text() const;

  protected:
    void showEvent(QShowEvent* event) override;

  private:
    void start();
    void meet_project();

    SessionLink& link_;
    QMainWindow* window_;
    pqPythonShell* shell_ = nullptr;
    QStringList waiting_;  ///< lines of actions, from before Python was started
};

}  // namespace matrix::desktop
