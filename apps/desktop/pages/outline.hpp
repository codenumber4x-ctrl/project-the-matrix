#pragma once

#include <QLineEdit>
#include <QTreeWidget>
#include <QWidget>
#include <functional>
#include <map>

#include "apps/desktop/session.hpp"

namespace matrix::desktop {

/// Everything in the project, with its state.
class Outline : public QWidget {
    Q_OBJECT
  public:
    Outline(SessionLink& link, Selection& selection, QWidget* parent = nullptr);

    void refresh_outline();
    /// Shows only what fits: words of the name, kind:part, state:failed, or tag:left. Answers the IDs.
    QStringList filter_outline(const QString& words);
    [[nodiscard]] QStringList shown_ids() const;
    [[nodiscard]] QTreeWidget* tree() const { return tree_; }
    [[nodiscard]] QLineEdit* search() const { return search_; }
    /// Marks items that the 3D view hides.
    void set_hidden_check(std::function<bool(const QString&)> check) { is_hidden_ = std::move(check); }
    void update_hidden();

    [[nodiscard]] QSize sizeHint() const override;

  signals:
    void menu_wanted(const QPoint& place);
    void opened(const QString& id);  ///< double click or Enter

  private:
    void add(const Item& item);
    void selection_from_tree();
    void selection_to_tree();

    SessionLink& link_;
    Selection& selection_;
    QLineEdit* search_;
    QTreeWidget* tree_;
    std::map<std::string, QTreeWidgetItem*> rows_;    ///< by item ID
    std::map<std::string, QTreeWidgetItem*> groups_;  ///< by kind, and kind/tissue
    std::map<std::string, Item> items_;
    std::function<bool(const QString&)> is_hidden_;
    bool own_change_ = false;
};

/// Does this item fit the words of the filter?
bool fits(const Item& item, const QString& words);

}  // namespace matrix::desktop
