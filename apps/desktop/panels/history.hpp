#pragma once

#include <QTableWidget>
#include <QWidget>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// Every change of the project, the newest first. Any of them can be gone back to.
class HistoryPanel : public QWidget {
    Q_OBJECT
  public:
    explicit HistoryPanel(SessionLink& link, QWidget* parent = nullptr);

    void refresh();
    /// Undoes or redoes until this line is the last one that counts.
    void go_to(int row);
    [[nodiscard]] QTableWidget* table() const { return table_; }

  private:
    SessionLink& link_;
    QTableWidget* table_;
    std::vector<HistoryLine> lines_;  ///< as shown
};

}  // namespace matrix::desktop
