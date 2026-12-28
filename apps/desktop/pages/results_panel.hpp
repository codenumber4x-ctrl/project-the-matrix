#pragma once

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QScrollArea>
#include <QStackedWidget>

#include "apps/desktop/view/results_view.hpp"

namespace matrix::desktop {

/// The right side of the Results page: the chain of filters, what is shown by colour, and the movement.
class ResultsPanel : public QWidget {
    Q_OBJECT
  public:
    ResultsPanel(ResultsView& view, QWidget* parent = nullptr);

    void show_run(const QString& name, const QString& under);
    [[nodiscard]] QComboBox* value() const { return value_; }

  signals:
    void raw_wanted();

  private:
    void show_parts();
    void draw();

    ResultsView& view_;
    QLabel* name_;
    QLabel* under_;
    QStackedWidget* depth_;
    QComboBox *value_, *part_, *map_, *moved_;
    QLineEdit* range_;
    QFormLayout* rows_ = nullptr;
};

}  // namespace matrix::desktop
