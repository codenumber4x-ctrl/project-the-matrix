#pragma once

#include <QTableWidget>
#include <QWidget>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

/// The first thing a user sees: new, open, recent projects, examples, and the tools of this computer.
class StartScreen : public QWidget {
    Q_OBJECT
  public:
    explicit StartScreen(QWidget* parent = nullptr);

    void refresh();
    /// `tools` is the answer of CheckComputer.
    void show_tools(const Json& tools);
    [[nodiscard]] QTableWidget* recent() const { return recent_; }

  signals:
    void wanted(const Action& action);
    void project_wanted(const QString& folder);

  private:
    QTableWidget* recent_;
    QWidget* tools_;
};

}  // namespace matrix::desktop
