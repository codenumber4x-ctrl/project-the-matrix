#pragma once

#include <QComboBox>
#include <QLabel>
#include <QProgressBar>
#include <QScrollArea>
#include <QVBoxLayout>
#include <map>

#include "apps/desktop/pages/pages.hpp"

namespace matrix::desktop {

/// The right side: what the page has to say, and the settings of what is selected.
class Details : public QScrollArea {
    Q_OBJECT
  public:
    Details(SessionLink& link, Selection& selection, QWidget* parent = nullptr);

    void show_page(const Page& page);
    void refresh();
    [[nodiscard]] PageState state() const { return state_; }

  signals:
    void wanted(const Action& action);  ///< a button was pressed
    void raw_wanted(const QString& id);

  private:
    void add_heading(const QString& text);
    void add_text(const QString& text, const char* role);
    void add_button(const Action& action);
    void add_state();
    void update_progress();
    void add_item(const Item& item);
    void add_file_values(const Item& item);
    void add_setting(const Item& item, const std::string& path, const Json& value);
    void add_row(const QString& name, QWidget* field);

    SessionLink& link_;
    Selection& selection_;
    const Page* page_;
    PageState state_ = PageState::kEmpty;
    bool all_settings_ = false;
    QVBoxLayout* column_ = nullptr;
    struct Bar {
        QLabel* text;
        QProgressBar* bar;
    };
    std::map<int, Bar> bars_;  ///< by job number
};

}  // namespace matrix::desktop
