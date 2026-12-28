#pragma once

#include <QDialog>
#include <QLineEdit>
#include <QListWidget>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

/// Finds a command or a part while typing. Enter does it.
class SearchWindow : public QDialog {
    Q_OBJECT
  public:
    SearchWindow(SessionLink& link, std::vector<Action> window_actions, QWidget* parent);

    [[nodiscard]] QLineEdit* words() const { return words_; }
    [[nodiscard]] QListWidget* list() const { return list_; }

  signals:
    void wanted(const Action& action);
    void item_wanted(const QString& id);

  protected:
    bool eventFilter(QObject* object, QEvent* event) override;

  private:
    void refresh();
    void choose();

    SessionLink& link_;
    std::vector<Action> actions_;
    QLineEdit* words_;
    QListWidget* list_;
};

}  // namespace matrix::desktop
