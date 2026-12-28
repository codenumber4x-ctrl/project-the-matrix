#pragma once

#include <QTableWidget>
#include <QWidget>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// Long commands of this window, with their progress. Each can be cancelled.
class JobsPanel : public QWidget {
    Q_OBJECT
  public:
    explicit JobsPanel(SessionLink& link, QWidget* parent = nullptr);

    [[nodiscard]] QTableWidget* table() const { return table_; }

  private:
    void refresh();

    SessionLink& link_;
    QTableWidget* table_;
    QWidget* none_;
};

/// "1 min 12 s"
QString duration_text(double seconds);

}  // namespace matrix::desktop
