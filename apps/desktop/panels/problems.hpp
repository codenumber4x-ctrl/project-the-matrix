#pragma once

#include <QTableWidget>
#include <QWidget>
#include <vector>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// Everything that blocks or weakens the work. A click selects the item it is about.
class ProblemsPanel : public QWidget {
    Q_OBJECT
  public:
    ProblemsPanel(SessionLink& link, Selection& selection, QWidget* parent = nullptr);

    void show_problems();
    /// Adds a problem of an action. It stays until the project changes.
    void note(const QString& label, const Problem& problem, const std::string& state);
    [[nodiscard]] int count() const { return static_cast<int>(rows_.size()); }
    [[nodiscard]] QTableWidget* table() const { return table_; }

  signals:
    void counted(int count);

  private:
    struct Row {
        std::string state;
        Problem problem;
        QString place;
        QString item;  ///< its ID, or empty
    };

    SessionLink& link_;
    Selection& selection_;
    QTableWidget* table_;
    QWidget* none_;
    std::vector<Row> rows_;
    std::vector<Row> notes_;  ///< from actions, until the project changes
};

}  // namespace matrix::desktop
