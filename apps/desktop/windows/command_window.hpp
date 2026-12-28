#pragma once

#include <QDialog>

#include "apps/desktop/forms/form_builder.hpp"

namespace matrix::desktop {

/// The form of one command. It stays beside the work, so that items can still be chosen in the 3D view.
class CommandWindow : public QDialog {
    Q_OBJECT
  public:
    CommandWindow(const CommandInfo& info, SessionLink& link, Selection& selection, const Json& preset,
                  QWidget* parent);

    [[nodiscard]] Form& form() { return *form_; }
    void start();

  private:
    void show_mistake(const QString& text);

    CommandInfo info_;
    SessionLink& link_;
    Form* form_;
    QLabel* mistake_;
};

}  // namespace matrix::desktop
